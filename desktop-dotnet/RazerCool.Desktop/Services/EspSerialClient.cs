using System.IO.Ports;
using System.Text.Json;
using RazerCool.Desktop.Models;

namespace RazerCool.Desktop.Services;

public sealed class EspSerialClient : IDisposable
{
    private readonly object _lock = new();
    private SerialPort? _port;
    private string _portName = string.Empty;
    private int _baudRate;

    public static string[] ListPorts()
    {
        return SerialPort.GetPortNames().OrderBy(p => p, StringComparer.OrdinalIgnoreCase).ToArray();
    }

    public void Disconnect()
    {
        lock (_lock)
        {
            CloseUnsafe();
        }
    }

    private void CloseUnsafe()
    {
        if (_port is null) return;
        try { _port.Close(); } catch { /* ignore */ }
        try { _port.Dispose(); } catch { /* ignore */ }
        _port = null;
        _portName = string.Empty;
        _baudRate = 0;
    }

    public string? AutoDetectPort(int baudRate)
    {
        foreach (var candidate in ListPorts())
        {
            try
            {
                var status = GetStatus(candidate, baudRate);
                if (string.Equals(status.Device, "RazerCool-ESP", StringComparison.Ordinal))
                {
                    return candidate;
                }
            }
            catch
            {
                Disconnect();
            }
        }
        return null;
    }

    private T SendAndRead<T>(string portName, int baudRate, object payload, string expectedType, int timeoutMs = 2000)
    {
        if (string.IsNullOrWhiteSpace(portName))
        {
            throw new InvalidOperationException("Buscando puerto COM del ESP32...");
        }

        lock (_lock)
        {
            if (_port is null || !_port.IsOpen || !string.Equals(_portName, portName, StringComparison.OrdinalIgnoreCase) || _baudRate != baudRate)
            {
                CloseUnsafe();
                var port = new SerialPort(portName, baudRate)
                {
                    NewLine = "\n",
                    ReadTimeout = 500,
                    WriteTimeout = 500,
                    DtrEnable = false,
                    RtsEnable = false
                };
                port.Open();
                _port = port;
                _portName = portName;
                _baudRate = baudRate;
            }

            try
            {
                var line = JsonSerializer.Serialize(payload);
                _port.WriteLine(line);

                var deadline = DateTime.UtcNow.AddMilliseconds(timeoutMs);
                while (DateTime.UtcNow < deadline)
                {
                    string raw;
                    try
                    {
                        raw = _port.ReadLine().Trim();
                    }
                    catch (TimeoutException)
                    {
                        continue;
                    }

                    if (!raw.StartsWith('{')) continue;

                    using var doc = JsonDocument.Parse(raw);
                    var root = doc.RootElement;
                    var msgType = root.TryGetProperty("type", out var tProp) ? tProp.GetString() : null;

                    if (msgType == "error")
                    {
                        var detail = root.TryGetProperty("detail", out var dProp)
                            ? dProp.GetString()
                            : "Error desconocido del ESP32";
                        throw new InvalidOperationException($"ESP32 (serie): {detail}");
                    }

                    if (msgType == expectedType && root.TryGetProperty("data", out var data))
                    {
                        return data.Deserialize<T>()
                               ?? throw new InvalidOperationException("JSON inválido en respuesta serie");
                    }
                }

                throw new TimeoutException($"Timeout esperando '{expectedType}' en {portName}");
            }
            catch (TimeoutException)
            {
                throw;
            }
            catch (InvalidOperationException)
            {
                throw;
            }
            catch
            {
                CloseUnsafe();
                throw;
            }
        }
    }

    public StatusDto GetStatus(string portName, int baudRate)
        => SendAndRead<StatusDto>(portName, baudRate, new { type = "get_status" }, "status");

    public ConfigDto GetConfig(string portName, int baudRate)
        => SendAndRead<ConfigDto>(portName, baudRate, new { type = "get_config" }, "config");

    public ConfigDto SaveConfig(string portName, int baudRate, ConfigDto cfg)
        => SendAndRead<ConfigDto>(portName, baudRate, new { type = "save_config", data = cfg }, "config");

    public StatusDto SetManualDuty(string portName, int baudRate, int dutyPct)
        => SendAndRead<StatusDto>(portName, baudRate, new { type = "set_duty", dutyPct = Math.Clamp(dutyPct, 0, 100) }, "status");

    public StatusDto SendTemps(string portName, int baudRate, float? gpuTempC, float? cpuTempC)
    {
        var body = new Dictionary<string, object> { ["type"] = "set_temp" };
        if (gpuTempC.HasValue) body["gpuTempC"] = gpuTempC.Value;
        if (cpuTempC.HasValue) body["cpuTempC"] = cpuTempC.Value;
        return SendAndRead<StatusDto>(portName, baudRate, body, "status");
    }

    public ConfigDto SetMode(string portName, int baudRate, ControlMode mode)
    {
        var cfg = GetConfig(portName, baudRate);
        cfg.Mode = mode == ControlMode.Manual ? "manual" : "auto";
        return SaveConfig(portName, baudRate, cfg);
    }

    public List<WifiNetworkDto> ScanWifi(string portName, int baudRate)
        => SendAndRead<List<WifiNetworkDto>>(portName, baudRate, new { type = "wifi_scan" }, "wifi_scan", timeoutMs: 7000);

    public WifiStatusDto GetWifiStatus(string portName, int baudRate)
        => SendAndRead<WifiStatusDto>(portName, baudRate, new { type = "wifi_status" }, "wifi_status");

    public WifiStatusDto SaveWifi(string portName, int baudRate, WifiConfigRequest cfg)
        => SendAndRead<WifiStatusDto>(portName, baudRate, new { type = "wifi_save", data = cfg }, "wifi_status", timeoutMs: 4000);

    public void Dispose() => Disconnect();
}
