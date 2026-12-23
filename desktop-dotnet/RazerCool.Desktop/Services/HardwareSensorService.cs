using LibreHardwareMonitor.Hardware;

namespace RazerCool.Desktop.Services;

public sealed record SensorReading(string GpuName, float? GpuTempC, string CpuName, float? CpuTempC);

public sealed class HardwareSensorService : IDisposable
{
    private readonly Computer _computer;
    private readonly object _lock = new();

    public HardwareSensorService()
    {
        _computer = new Computer
        {
            IsCpuEnabled = true,
            IsGpuEnabled = true
        };
        _computer.Open();
    }

    public SensorReading Read()
    {
        lock (_lock)
        {
            string gpuName = "Sin sensor GPU";
            float? gpuTemp = null;
            string cpuName = "Sin sensor CPU";
            float? cpuTemp = null;

            foreach (var hw in _computer.Hardware)
            {
                hw.Update();

                if (hw.HardwareType is HardwareType.GpuNvidia or HardwareType.GpuAmd or HardwareType.GpuIntel)
                {
                    var core = hw.Sensors
                        .Where(s => s.SensorType == SensorType.Temperature && s.Value.HasValue)
                        .OrderBy(s => s.Name.Contains("Core", StringComparison.OrdinalIgnoreCase) ? 0 : 1)
                        .FirstOrDefault();
                    if (core?.Value is float t && float.IsFinite(t) && t is >= 0 and <= 120)
                    {
                        gpuName = hw.Name;
                        gpuTemp = t;
                    }
                }
                else if (hw.HardwareType == HardwareType.Cpu)
                {
                    var pkg = hw.Sensors
                        .Where(s => s.SensorType == SensorType.Temperature && s.Value.HasValue)
                        .OrderBy(s =>
                            s.Name.Contains("Package", StringComparison.OrdinalIgnoreCase) ||
                            s.Name.Contains("Tctl", StringComparison.OrdinalIgnoreCase) ||
                            s.Name.Contains("Tdie", StringComparison.OrdinalIgnoreCase)
                                ? 0
                                : 1)
                        .FirstOrDefault();
                    if (pkg?.Value is float t && float.IsFinite(t) && t is >= 0 and <= 120)
                    {
                        cpuName = hw.Name;
                        cpuTemp = t;
                    }
                }
            }

            return new SensorReading(gpuName, gpuTemp, cpuName, cpuTemp);
        }
    }

    public void Dispose()
    {
        lock (_lock)
        {
            _computer.Close();
        }
    }
}
