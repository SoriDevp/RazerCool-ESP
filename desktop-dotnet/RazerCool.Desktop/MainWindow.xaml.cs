using System.ComponentModel;
using System.Drawing;
using System.Net;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Forms;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Shapes;
using System.Windows.Threading;
using RazerCool.Desktop.Models;
using RazerCool.Desktop.Services;
using Brush = System.Windows.Media.Brush;
using Brushes = System.Windows.Media.Brushes;
using Color = System.Windows.Media.Color;
using MouseEventArgs = System.Windows.Input.MouseEventArgs;
using Point = System.Windows.Point;

namespace RazerCool.Desktop;

public partial class MainWindow : Window
{
    private const double CurveTempMin = 20;
    private const double CurveTempMax = 100;

    private readonly ClientSettings _settings = new();
    private ConfigDto _config = new();
    private readonly List<TelemetrySample> _samples = new();
    private readonly EspSerialClient _serial = new();
    private readonly EspHttpClient _http = new();
    private readonly HardwareSensorService _sensors = new();
    private readonly DispatcherTimer _timer;
    private readonly DispatcherTimer _dutyDebounceTimer;
    private readonly DispatcherTimer _toastTimer;
    private readonly NotifyIcon _trayIcon;

    private bool _paused;
    private bool _allowClose;
    private bool _isPolling;
    private bool _suppressDutySend;
    private bool _configSynced;
    private int _pendingDuty = 50;
    private int _draggingIdx = -1;
    private float? _lastControlTemp;

    public MainWindow(bool startMinimized)
    {
        InitializeComponent();

        ConnModeCombo.SelectedIndex = 0; // Serial por defecto
        RefreshComPorts();
        AutostartCheck.IsChecked = AutostartService.IsEnabled();
        ApplyConfigToUi();

        _trayIcon = BuildTrayIcon();
        if (startMinimized)
        {
            Hide();
        }

        _timer = new DispatcherTimer { Interval = TimeSpan.FromMilliseconds(_settings.PollIntervalMs) };
        _timer.Tick += async (_, _) => await PollOnceAsync();
        _timer.Start();

        _dutyDebounceTimer = new DispatcherTimer { Interval = TimeSpan.FromMilliseconds(180) };
        _dutyDebounceTimer.Tick += async (_, _) =>
        {
            _dutyDebounceTimer.Stop();
            if (!_paused)
            {
                await ApplyDutyAsync(_pendingDuty);
            }
        };

        _toastTimer = new DispatcherTimer { Interval = TimeSpan.FromSeconds(5) };
        _toastTimer.Tick += (_, _) =>
        {
            _toastTimer.Stop();
            ToastOverlay.Visibility = Visibility.Collapsed;
        };

        Loaded += (_, _) =>
        {
            DrawCurve();
            DrawStats();
        };
    }

    private int GetMaxSamples()
        => Math.Max(60, _settings.HistoryMinutes * 60 * 1000 / Math.Max(500, _settings.PollIntervalMs));

    private NotifyIcon BuildTrayIcon()
    {
        var menu = new ContextMenuStrip();
        menu.Items.Add("Mostrar RazerCool-ESP", null, (_, _) => Dispatcher.Invoke(() => { Show(); WindowState = WindowState.Normal; Activate(); }));
        menu.Items.Add("Modo automático", null, (_, _) => _ = SetModeAsync(ControlMode.Auto));
        menu.Items.Add("Emergencia 100%", null, (_, _) => _ = ApplyDutyAsync(100));
        menu.Items.Add("Salir", null, (_, _) => Dispatcher.Invoke(() => { _allowClose = true; Close(); }));

        Icon trayGraphic;
        var resStream = System.Windows.Application.GetResourceStream(new Uri("pack://application:,,,/razercool-esp.ico"));
        trayGraphic = resStream is not null
            ? new Icon(resStream.Stream)
            : SystemIcons.Application;

        var icon = new NotifyIcon
        {
            Icon = trayGraphic,
            Text = "RazerCool-ESP",
            Visible = true,
            ContextMenuStrip = menu
        };
        icon.MouseClick += (_, e) =>
        {
            if (e.Button == MouseButtons.Left)
            {
                Dispatcher.Invoke(() => { Show(); WindowState = WindowState.Normal; Activate(); });
            }
        };
        return icon;
    }

    protected override void OnClosing(CancelEventArgs e)
    {
        if (!_allowClose)
        {
            e.Cancel = true;
            Hide();
            return;
        }
        _timer.Stop();
        _dutyDebounceTimer.Stop();
        _toastTimer.Stop();
        _trayIcon.Visible = false;
        _trayIcon.Dispose();
        _serial.Dispose();
        _http.Dispose();
        _sensors.Dispose();
        base.OnClosing(e);
        System.Windows.Application.Current.Shutdown();
    }

    private void ShowNotice(string msg, string title = "Configuración guardada")
    {
        var okBrush = (Brush)FindResource("OkBrush");
        ToastOverlay.BorderBrush = okBrush;
        ToastIconBg.BorderBrush = okBrush;
        ToastIconBg.Background = new SolidColorBrush(Color.FromArgb(34, 46, 229, 157));
        ToastIconGlyph.Text = "✓";
        ToastIconGlyph.Foreground = okBrush;
        ToastTitle.Text = title;
        ToastMessage.Text = msg;
        ToastOverlay.Visibility = Visibility.Visible;
        _toastTimer.Stop();
        _toastTimer.Start();
    }

    private void ShowError(string msg, string title = "Error")
    {
        var errBrush = (Brush)FindResource("ErrorBrush");
        ToastOverlay.BorderBrush = errBrush;
        ToastIconBg.BorderBrush = errBrush;
        ToastIconBg.Background = new SolidColorBrush(Color.FromArgb(34, 255, 92, 92));
        ToastIconGlyph.Text = "!";
        ToastIconGlyph.Foreground = errBrush;
        ToastTitle.Text = title;
        ToastMessage.Text = msg;
        ToastOverlay.Visibility = Visibility.Visible;
        _toastTimer.Stop();
        _toastTimer.Start();
    }

    private void ToastOverlay_Click(object sender, MouseButtonEventArgs e)
    {
        _toastTimer.Stop();
        ToastOverlay.Visibility = Visibility.Collapsed;
    }

    private async Task PollOnceAsync()
    {
        if (_isPolling) return;
        _isPolling = true;
        try
        {
            var reading = await Task.Run(() => _sensors.Read());
            GpuTempText.Text = reading.GpuTempC.HasValue ? $"{reading.GpuTempC.Value:0}°C" : "—";
            CpuTempText.Text = reading.CpuTempC.HasValue ? $"{reading.CpuTempC.Value:0}°C" : "—";
            GpuNameText.Text = reading.GpuName;
            CpuNameText.Text = reading.CpuName;

            StatusDto? status = null;
            if (_paused)
            {
                _configSynced = false;
                SetConnectionUi(false, "Desconectado");
                DutyText.Text = "—";
                RpmText.Text = "— RPM";
                FailsafeBadge.Visibility = Visibility.Collapsed;
            }
            else
            {
                try
                {
                    if (_settings.ConnectionMode == ConnectionMode.Serial)
                    {
                        var port = _settings.SerialPort;
                        if (string.IsNullOrWhiteSpace(port))
                        {
                            port = await Task.Run(() => _serial.AutoDetectPort(_settings.SerialBaud)) ?? string.Empty;
                            if (!string.IsNullOrWhiteSpace(port))
                            {
                                _settings.SerialPort = port;
                            }
                        }
                        status = await Task.Run(() =>
                            reading.GpuTempC.HasValue || reading.CpuTempC.HasValue
                                ? _serial.SendTemps(port, _settings.SerialBaud, reading.GpuTempC, reading.CpuTempC)
                                : _serial.GetStatus(port, _settings.SerialBaud));
                    }
                    else
                    {
                        status = reading.GpuTempC.HasValue || reading.CpuTempC.HasValue
                            ? await _http.SendTempsAsync(_settings.Host, _settings.ApiToken, reading.GpuTempC, reading.CpuTempC)
                            : await _http.GetStatusAsync(_settings.Host, _settings.ApiToken);
                    }

                    var logicalDuty = DutyScale.MapHardwareToLogical(status.AppliedDutyPct, _config.MinDutyPct);
                    DutyText.Text = $"{logicalDuty}%";
                    RpmText.Text = $"{status.Rpm} RPM · PWM {status.AppliedDutyPct}%";
                    if (status.Mode == "auto" && !_dutyDebounceTimer.IsEnabled)
                    {
                        _suppressDutySend = true;
                        DutySlider.Value = logicalDuty;
                        _suppressDutySend = false;
                    }
                    FailsafeBadge.Visibility = status.FailsafeActive ? Visibility.Visible : Visibility.Collapsed;
                    SetConnectionUi(true, "Conectado");

                    if (!_configSynced)
                    {
                        _config = _settings.ConnectionMode == ConnectionMode.Serial
                            ? await Task.Run(() => _serial.GetConfig(_settings.SerialPort, _settings.SerialBaud))
                            : await _http.GetConfigAsync(_settings.Host, _settings.ApiToken);
                        _configSynced = true;
                        ApplyConfigToUi();
                    }
                }
                catch (Exception ex)
                {
                    _configSynced = false;
                    if (_settings.ConnectionMode == ConnectionMode.Serial && !string.IsNullOrWhiteSpace(_settings.SerialPort))
                    {
                        _settings.SerialPort = string.Empty;
                    }
                    DutyText.Text = "—";
                    RpmText.Text = "— RPM";
                    FailsafeBadge.Visibility = Visibility.Collapsed;
                    SetConnectionUi(false, "Sin conexión");
                    ShowError(ex.Message);
                }
            }

            var gpu = reading.GpuTempC ?? status?.GpuTempC;
            var cpu = reading.CpuTempC ?? status?.CpuTempC;
            _lastControlTemp = (gpu, cpu) switch
            {
                (float g, float c) => Math.Max(g, c),
                (float g, null) => g,
                (null, float c) => c,
                _ => null
            };

            _samples.Add(new TelemetrySample
            {
                GpuTempC = gpu,
                CpuTempC = cpu,
                DutyPct = status is not null
                    ? DutyScale.MapHardwareToLogical(status.AppliedDutyPct, _config.MinDutyPct)
                    : null,
                Rpm = status?.Rpm
            });
            var maxSamples = GetMaxSamples();
            while (_samples.Count > maxSamples) _samples.RemoveAt(0);

            DrawCurve();
            if (CurvesTab.Visibility == Visibility.Visible)
            {
                DrawStats();
            }
        }
        finally
        {
            _isPolling = false;
        }
    }

    private void SetConnectionUi(bool connected, string state)
    {
        StatusDot.Fill = (Brush)FindResource(connected ? "OkBrush" : "ErrorBrush");
        ConnectionText.Text = state;
        TransportBadge.Text = _settings.ConnectionMode == ConnectionMode.Serial ? "USB SERIE" : "WI-FI";
    }

    private void ApplyConfigToUi()
    {
        MinDutyBox.Text = _config.MinDutyPct.ToString();
        HystBox.Text = _config.HysteresisC.ToString("0.#");
        FailsafeDutyBox.Text = _config.FailsafeDutyPct.ToString();
        FailsafeTimeoutBox.Text = _config.FailsafeTimeoutSec.ToString();
        _suppressDutySend = true;
        DutySlider.Value = _config.ManualDutyPct;
        _suppressDutySend = false;
        SliderReadout.Text = $"{_config.ManualDutyPct} %";

        var isAuto = _config.Mode == "auto";
        AutoModeBtn.Style = (Style)FindResource(isAuto ? "PrimaryBtn" : "SecondaryBtn");
        ManualModeBtn.Style = (Style)FindResource(isAuto ? "SecondaryBtn" : "PrimaryBtn");
        DrawCurve();
    }

    private void RefreshComPorts()
    {
        ComPortCombo.Items.Clear();
        ComPortCombo.Items.Add(new ComboBoxItem { Content = "Automático (detectar ESP32)", Tag = string.Empty });
        foreach (var p in EspSerialClient.ListPorts())
        {
            ComPortCombo.Items.Add(new ComboBoxItem { Content = p, Tag = p });
        }
        ComPortCombo.SelectedIndex = 0;
    }

    private void SelectTab(string tab)
    {
        HomeTab.Visibility = tab == "home" ? Visibility.Visible : Visibility.Collapsed;
        CurvesTab.Visibility = tab == "curves" ? Visibility.Visible : Visibility.Collapsed;
        SettingsTab.Visibility = tab == "settings" ? Visibility.Visible : Visibility.Collapsed;

        TabHomeBtn.Style = (Style)FindResource(tab == "home" ? "PrimaryBtn" : "SecondaryBtn");
        TabCurvesBtn.Style = (Style)FindResource(tab == "curves" ? "PrimaryBtn" : "SecondaryBtn");
        TabSettingsBtn.Style = (Style)FindResource(tab == "settings" ? "PrimaryBtn" : "SecondaryBtn");

        if (tab == "curves") DrawStats();
        if (tab == "home") DrawCurve();
    }

    private void TabHomeBtn_Click(object sender, RoutedEventArgs e) => SelectTab("home");
    private void TabCurvesBtn_Click(object sender, RoutedEventArgs e) => SelectTab("curves");
    private void TabSettingsBtn_Click(object sender, RoutedEventArgs e) => SelectTab("settings");

    private void PauseBtn_Click(object sender, RoutedEventArgs e)
    {
        _paused = !_paused;
        if (_paused)
        {
            _configSynced = false;
            _serial.Disconnect();
            PauseBtn.Content = "RECONECTAR";
            PauseBtn.Style = (Style)FindResource("PrimaryBtn");
        }
        else
        {
            PauseBtn.Content = "DESCONECTAR";
            PauseBtn.Style = (Style)FindResource("SecondaryBtn");
        }
    }

    private async Task SetModeAsync(ControlMode mode)
    {
        try
        {
            _config = _settings.ConnectionMode == ConnectionMode.Serial
                ? await Task.Run(() => _serial.SetMode(_settings.SerialPort, _settings.SerialBaud, mode))
                : await _http.SetModeAsync(_settings.Host, _settings.ApiToken, mode);
            ApplyConfigToUi();
        }
        catch (Exception ex)
        {
            ShowError(ex.Message);
        }
    }

    private async Task ApplyDutyAsync(int duty)
    {
        try
        {
            if (_settings.ConnectionMode == ConnectionMode.Serial)
            {
                await Task.Run(() => _serial.SetManualDuty(_settings.SerialPort, _settings.SerialBaud, duty));
            }
            else
            {
                await _http.SetManualDutyAsync(_settings.Host, _settings.ApiToken, duty);
            }
            _config.Mode = "manual";
            _config.ManualDutyPct = duty;
            ApplyConfigToUi();
        }
        catch (Exception ex)
        {
            ShowError(ex.Message);
        }
    }

    private async void AutoModeBtn_Click(object sender, RoutedEventArgs e) => await SetModeAsync(ControlMode.Auto);
    private async void ManualModeBtn_Click(object sender, RoutedEventArgs e) => await SetModeAsync(ControlMode.Manual);

    private void DutySlider_ValueChanged(object sender, RoutedPropertyChangedEventArgs<double> e)
    {
        var duty = (int)Math.Round(e.NewValue);
        if (SliderReadout is not null)
        {
            SliderReadout.Text = $"{duty} %";
        }
        if (!IsLoaded || _suppressDutySend) return;
        _pendingDuty = duty;
        _dutyDebounceTimer.Stop();
        _dutyDebounceTimer.Start();
    }

    private async void SaveConfigBtn_Click(object sender, RoutedEventArgs e)
    {
        try
        {
            _config.MinDutyPct = Math.Clamp(int.Parse(MinDutyBox.Text), 0, 80);
            _config.HysteresisC = Math.Clamp(float.Parse(HystBox.Text), 0, 10);
            _config.FailsafeDutyPct = Math.Clamp(int.Parse(FailsafeDutyBox.Text), 30, 100);
            _config.FailsafeTimeoutSec = Math.Clamp(int.Parse(FailsafeTimeoutBox.Text), 5, 60);

            _config = _settings.ConnectionMode == ConnectionMode.Serial
                ? await Task.Run(() => _serial.SaveConfig(_settings.SerialPort, _settings.SerialBaud, _config))
                : await _http.SaveConfigAsync(_settings.Host, _settings.ApiToken, _config);

            ApplyConfigToUi();
            ShowNotice("Configuración guardada en NVS.");
        }
        catch (Exception ex)
        {
            ShowError(ex.Message);
        }
    }

    private void ConnModeCombo_SelectionChanged(object sender, SelectionChangedEventArgs e)
    {
        if (SerialSettingsRow is null || WifiHostBox is null) return;
        var isSerial = (ConnModeCombo.SelectedItem as ComboBoxItem)?.Tag as string == "serial";
        SerialSettingsRow.Visibility = isSerial ? Visibility.Visible : Visibility.Collapsed;
        WifiHostBox.Visibility = isSerial ? Visibility.Collapsed : Visibility.Visible;
        if (WifiTokenPanel is not null)
        {
            WifiTokenPanel.Visibility = isSerial ? Visibility.Collapsed : Visibility.Visible;
        }
        if (BaudPanel is not null)
        {
            BaudPanel.Visibility = isSerial ? Visibility.Visible : Visibility.Collapsed;
        }
        if (EndpointLabel is not null)
        {
            EndpointLabel.Text = isSerial ? "PUERTO COM" : "DIRECCIÓN / HOST DEL ESP32";
        }
    }

    private void RefreshPorts_Click(object sender, RoutedEventArgs e) => RefreshComPorts();

    private void ApplySettingsBtn_Click(object sender, RoutedEventArgs e)
    {
        // Comunicación activa restringida a USB Serie por el momento.
        _settings.ConnectionMode = ConnectionMode.Serial;
        _settings.SerialPort = (ComPortCombo.SelectedItem as ComboBoxItem)?.Tag as string ?? string.Empty;
        _settings.SerialBaud = int.TryParse(BaudBox.Text, out var b) ? Math.Clamp(b, 9600, 921600) : 115200;
        _settings.Host = WifiHostBox.Text.Trim();
        _settings.ApiToken = TokenBox.Password.Trim();
        if (int.TryParse((HistoryCombo.SelectedItem as ComboBoxItem)?.Tag as string, out var mins))
        {
            _settings.HistoryMinutes = Math.Clamp(mins, 5, 240);
            CurvesHeaderText.Text = mins >= 60
                ? $"MONITOR DE CURVAS (HISTÓRICO {mins / 60} HORA{(mins >= 120 ? "S" : "")} · ESTILO RIVATUNER)"
                : $"MONITOR DE CURVAS (HISTÓRICO {mins} MIN · ESTILO RIVATUNER)";
            var maxSamples = GetMaxSamples();
            while (_samples.Count > maxSamples) _samples.RemoveAt(0);
        }
        _serial.Disconnect();
        ShowNotice("Ajustes de conexión y gráficas aplicados (modo activo: USB Serie).");
    }

    private void WifiIpModeCombo_SelectionChanged(object sender, SelectionChangedEventArgs e)
    {
        if (WifiStaticIpPanel1 is null) return;
        var vis = (WifiIpModeCombo.SelectedItem as ComboBoxItem)?.Tag as string == "static"
            ? Visibility.Visible
            : Visibility.Collapsed;
        WifiStaticIpPanel1.Visibility = vis;
        WifiStaticIpPanel2.Visibility = vis;
        WifiStaticIpPanel3.Visibility = vis;
        WifiStaticIpPanel4.Visibility = vis;
    }

    private async void WifiScanBtn_Click(object sender, RoutedEventArgs e)
    {
        if (_paused || string.IsNullOrWhiteSpace(_settings.SerialPort))
        {
            ShowError("Conecta primero el ESP32 por USB Serie para buscar redes Wi-Fi.");
            return;
        }
        WifiScanBtn.IsEnabled = false;
        WifiProvisionStatusText.Text = "Escaneando redes Wi-Fi…";
        try
        {
            var networks = await Task.Run(() => _serial.ScanWifi(_settings.SerialPort, _settings.SerialBaud));
            WifiSsidCombo.Items.Clear();
            foreach (var net in networks.OrderByDescending(n => n.Rssi))
            {
                var lockMark = net.Secured ? " [Segura]" : "";
                WifiSsidCombo.Items.Add(new ComboBoxItem
                {
                    Content = $"{net.Ssid} ({net.Rssi} dBm){lockMark}",
                    Tag = net.Ssid
                });
            }
            if (WifiSsidCombo.Items.Count > 0)
            {
                WifiSsidCombo.SelectedIndex = 0;
            }
            WifiProvisionStatusText.Text = $"Redes encontradas: {networks.Count}";
        }
        catch (Exception ex)
        {
            WifiProvisionStatusText.Text = "Error escaneando redes";
            ShowError(ex.Message);
        }
        finally
        {
            WifiScanBtn.IsEnabled = true;
        }
    }

    private async void WifiStatusBtn_Click(object sender, RoutedEventArgs e)
    {
        if (_paused || string.IsNullOrWhiteSpace(_settings.SerialPort))
        {
            ShowError("Conecta primero el ESP32 por USB Serie para leer el estado Wi-Fi.");
            return;
        }
        try
        {
            var st = await Task.Run(() => _serial.GetWifiStatus(_settings.SerialPort, _settings.SerialBaud));
            if (string.IsNullOrWhiteSpace(st.Ssid))
            {
                WifiProvisionStatusText.Text = "Sin red Wi-Fi configurada en NVS.";
            }
            else
            {
                var conn = st.Connected ? $"Conectado ({st.Ip}, {st.RssiDbm} dBm)" : "Guardada (sin conectar)";
                WifiProvisionStatusText.Text = $"{st.Ssid} · {conn}";
            }
            WifiIpModeCombo.SelectedIndex = st.UseStaticIp ? 1 : 0;
            if (!string.IsNullOrWhiteSpace(st.Ip)) WifiStaticIpBox.Text = st.Ip;
            if (!string.IsNullOrWhiteSpace(st.Gateway)) WifiGatewayBox.Text = st.Gateway;
            if (!string.IsNullOrWhiteSpace(st.Subnet)) WifiSubnetBox.Text = st.Subnet;
            WifiDnsBox.Text = st.Dns;
        }
        catch (Exception ex)
        {
            ShowError(ex.Message);
        }
    }

    private async void WifiSaveBtn_Click(object sender, RoutedEventArgs e)
    {
        if (_paused || string.IsNullOrWhiteSpace(_settings.SerialPort))
        {
            ShowError("Conecta primero el ESP32 por USB Serie para guardar la configuración Wi-Fi.");
            return;
        }

        var ssid = (WifiSsidCombo.SelectedItem as ComboBoxItem)?.Tag as string ?? string.Empty;
        if (string.IsNullOrWhiteSpace(ssid))
        {
            ShowError("Pulsa 'BUSCAR REDES' y selecciona una red Wi-Fi.");
            return;
        }

        var useStatic = (WifiIpModeCombo.SelectedItem as ComboBoxItem)?.Tag as string == "static";
        var ip = WifiStaticIpBox.Text.Trim();
        var gw = WifiGatewayBox.Text.Trim();
        var sn = string.IsNullOrWhiteSpace(WifiSubnetBox.Text) ? "255.255.255.0" : WifiSubnetBox.Text.Trim();
        var dns = WifiDnsBox.Text.Trim();

        if (useStatic)
        {
            if (!IPAddress.TryParse(ip, out _) || !IPAddress.TryParse(gw, out _) || !IPAddress.TryParse(sn, out _))
            {
                ShowError("Revisa el formato IPv4 de IP estática, puerta de enlace y máscara de subred.");
                return;
            }
            if (!string.IsNullOrWhiteSpace(dns) && !IPAddress.TryParse(dns, out _))
            {
                ShowError("El DNS no tiene un formato IPv4 válido.");
                return;
            }
        }

        WifiSaveBtn.IsEnabled = false;
        try
        {
            var req = new WifiConfigRequest
            {
                Ssid = ssid,
                Password = WifiPwdBox.Password,
                UseStaticIp = useStatic,
                Ip = useStatic ? ip : string.Empty,
                Gateway = useStatic ? gw : string.Empty,
                Subnet = sn,
                Dns = useStatic ? dns : string.Empty
            };
            var st = await Task.Run(() => _serial.SaveWifi(_settings.SerialPort, _settings.SerialBaud, req));
            WifiPwdBox.Clear();
            WifiProvisionStatusText.Text = $"Guardada '{st.Ssid}' en NVS ({(st.UseStaticIp ? "IP estática" : "DHCP")}).";
            ShowNotice("Configuración Wi-Fi guardada en la NVS del ESP32.");
        }
        catch (Exception ex)
        {
            ShowError(ex.Message);
        }
        finally
        {
            WifiSaveBtn.IsEnabled = true;
        }
    }

    private void AutostartCheck_Changed(object sender, RoutedEventArgs e)
    {
        if (!IsLoaded) return;
        try
        {
            AutostartService.SetEnabled(AutostartCheck.IsChecked == true);
        }
        catch (Exception ex)
        {
            ShowError(ex.Message);
        }
    }

    private void CurveCanvas_SizeChanged(object sender, SizeChangedEventArgs e) => DrawCurve();

    private void DrawCurve()
    {
        if (CurveCanvas is null || CurveCanvas.ActualWidth < 100) return;
        CurveCanvas.Children.Clear();

        var w = CurveCanvas.ActualWidth;
        var h = CurveCanvas.ActualHeight;
        const double padL = 38, padR = 16, padT = 18, padB = 26;
        var pw = w - padL - padR;
        var ph = h - padT - padB;

        double TX(double t) => padL + ((t - CurveTempMin) / (CurveTempMax - CurveTempMin)) * pw;
        double DY(double d) => padT + ((100 - d) / 100.0) * ph;

        var gridBrush = new SolidColorBrush(Color.FromArgb(38, 0, 210, 255));
        for (int d = 0; d <= 100; d += 25)
        {
            CurveCanvas.Children.Add(new Line { X1 = padL, Y1 = DY(d), X2 = w - padR, Y2 = DY(d), Stroke = gridBrush, StrokeThickness = 1 });
            var lbl = new TextBlock { Text = $"{d}%", FontSize = 10, Foreground = (Brush)FindResource("MutedBrush") };
            Canvas.SetLeft(lbl, 4);
            Canvas.SetTop(lbl, DY(d) - 7);
            CurveCanvas.Children.Add(lbl);
        }

        for (int t = 20; t <= 100; t += 10)
        {
            CurveCanvas.Children.Add(new Line { X1 = TX(t), Y1 = padT, X2 = TX(t), Y2 = h - padB, Stroke = gridBrush, StrokeThickness = 1 });
            var lbl = new TextBlock { Text = $"{t}°C", FontSize = 10, Foreground = (Brush)FindResource("MutedBrush") };
            Canvas.SetLeft(lbl, TX(t) - 12);
            Canvas.SetTop(lbl, h - 20);
            CurveCanvas.Children.Add(lbl);
        }

        if (_lastControlTemp.HasValue)
        {
            var tx = TX(Math.Clamp(_lastControlTemp.Value, CurveTempMin, CurveTempMax));
            CurveCanvas.Children.Add(new Line
            {
                X1 = tx, Y1 = padT, X2 = tx, Y2 = h - padB,
                Stroke = (Brush)FindResource("WarnBrush"),
                StrokeThickness = 1.5,
                StrokeDashArray = new DoubleCollection { 4, 3 }
            });
        }

        var line = new Polyline { Stroke = (Brush)FindResource("AccentBrush"), StrokeThickness = 2.5 };
        foreach (var pt in _config.Curve)
        {
            line.Points.Add(new Point(TX(pt.TempC), DY(pt.DutyPct)));
        }
        CurveCanvas.Children.Add(line);

        for (int i = 0; i < _config.Curve.Count; i++)
        {
            var idx = i;
            var pt = _config.Curve[i];
            var dot = new Ellipse
            {
                Width = 14, Height = 14,
                Fill = new SolidColorBrush(Color.FromRgb(10, 13, 17)),
                Stroke = (Brush)FindResource("AccentBrush"),
                StrokeThickness = 2.5,
                Cursor = System.Windows.Input.Cursors.Hand
            };
            dot.MouseLeftButtonDown += (_, _) => _draggingIdx = idx;
            Canvas.SetLeft(dot, TX(pt.TempC) - 7);
            Canvas.SetTop(dot, DY(pt.DutyPct) - 7);
            CurveCanvas.Children.Add(dot);

            var txt = new TextBlock { Text = $"{pt.TempC:0}°/{pt.DutyPct}%", FontSize = 9, Foreground = Brushes.White };
            Canvas.SetLeft(txt, TX(pt.TempC) - 16);
            Canvas.SetTop(txt, Math.Max(2, DY(pt.DutyPct) - 21));
            CurveCanvas.Children.Add(txt);
        }
    }

    private void CurveCanvas_MouseMove(object sender, MouseEventArgs e)
    {
        if (_draggingIdx < 0 || e.LeftButton != MouseButtonState.Pressed) return;
        var pos = e.GetPosition(CurveCanvas);
        const double padL = 38, padR = 16, padT = 18, padB = 26;
        var pw = CurveCanvas.ActualWidth - padL - padR;
        var ph = CurveCanvas.ActualHeight - padT - padB;
        if (pw <= 0 || ph <= 0) return;

        var rawTemp = CurveTempMin + ((pos.X - padL) / pw) * (CurveTempMax - CurveTempMin);
        var rawDuty = 100 - ((pos.Y - padT) / ph) * 100;

        var prevTemp = _draggingIdx > 0 ? _config.Curve[_draggingIdx - 1].TempC + 1 : CurveTempMin;
        var nextTemp = _draggingIdx < _config.Curve.Count - 1 ? _config.Curve[_draggingIdx + 1].TempC - 1 : CurveTempMax;

        _config.Curve[_draggingIdx].TempC = (float)Math.Round(Math.Clamp(rawTemp, prevTemp, nextTemp));
        _config.Curve[_draggingIdx].DutyPct = (int)Math.Round(Math.Clamp(rawDuty, 0, 100));
        DrawCurve();
    }

    private void CurveCanvas_MouseUp(object sender, MouseEventArgs e) => _draggingIdx = -1;

    private void StatsCanvas_SizeChanged(object sender, SizeChangedEventArgs e) => DrawStats();

    private void DrawStats()
    {
        DrawGraph(GpuGraphCanvas, GpuGraphHeader, "GPU TEMPERATURE", " °C", Color.FromRgb(255, 159, 28), _samples.Select(s => (double?)s.GpuTempC), 20, 100);
        DrawGraph(CpuGraphCanvas, CpuGraphHeader, "CPU TEMPERATURE", " °C", Color.FromRgb(255, 92, 138), _samples.Select(s => (double?)s.CpuTempC), 20, 100);
        DrawGraph(DutyGraphCanvas, DutyGraphHeader, "VELOCIDAD DEL VENTILADOR", " %", Color.FromRgb(0, 210, 255), _samples.Select(s => (double?)s.DutyPct), 0, 100);
        DrawGraph(RpmGraphCanvas, RpmGraphHeader, "FAN TACHOMETER", " RPM", Color.FromRgb(46, 229, 157), _samples.Select(s => (double?)s.Rpm), 0, 3000);
    }

    private static void DrawGraph(Canvas canvas, TextBlock header, string title, string unit, Color color, IEnumerable<double?> rawValues, double minBound, double maxBound)
    {
        if (canvas is null || canvas.ActualWidth < 80) return;
        canvas.Children.Clear();

        var values = rawValues.ToList();
        var numeric = values.Where(v => v.HasValue).Select(v => v!.Value).ToList();
        var cur = numeric.Count > 0 ? $"{numeric[^1]:0}{unit}" : "—";
        var min = numeric.Count > 0 ? $"{numeric.Min():0}{unit}" : "—";
        var max = numeric.Count > 0 ? $"{numeric.Max():0}{unit}" : "—";
        header.Text = $"{title}   |   MIN: {min}   MAX: {max}   ACT: {cur}";

        var w = canvas.ActualWidth;
        var h = canvas.ActualHeight;
        var gridBrush = new SolidColorBrush(Color.FromArgb(26, 255, 255, 255));
        for (int i = 1; i <= 3; i++)
        {
            var y = h * i / 4.0;
            canvas.Children.Add(new Line { X1 = 0, Y1 = y, X2 = w, Y2 = y, Stroke = gridBrush, StrokeThickness = 1, StrokeDashArray = new DoubleCollection { 3, 4 } });
        }

        if (numeric.Count == 0) return;
        var effMax = Math.Max(maxBound, numeric.Max());
        var span = Math.Max(1, effMax - minBound);
        var denom = Math.Max(1, values.Count - 1);

        var line = new Polyline { Stroke = new SolidColorBrush(color), StrokeThickness = 2 };
        for (int i = 0; i < values.Count; i++)
        {
            if (values[i] is not double v) continue;
            var x = (i / (double)denom) * w;
            var clamped = Math.Clamp(v, minBound, effMax);
            var y = 6 + (1 - (clamped - minBound) / span) * (h - 12);
            line.Points.Add(new Point(x, y));
        }
        canvas.Children.Add(line);
    }
}
