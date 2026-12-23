using System.Text.Json.Serialization;

namespace RazerCool.Desktop.Models;

public enum ControlMode
{
    Auto,
    Manual
}

public enum ConnectionMode
{
    Serial,
    Wifi
}

public sealed class CurvePointDto
{
    [JsonPropertyName("tempC")]
    public float TempC { get; set; }

    [JsonPropertyName("dutyPct")]
    public int DutyPct { get; set; }
}

public sealed class ConfigDto
{
    [JsonPropertyName("schemaVersion")]
    public int SchemaVersion { get; set; } = 1;

    [JsonPropertyName("mode")]
    public string Mode { get; set; } = "auto";

    [JsonPropertyName("minDutyPct")]
    public int MinDutyPct { get; set; } = 40;

    [JsonPropertyName("hysteresisC")]
    public float HysteresisC { get; set; } = 2.0f;

    [JsonPropertyName("failsafeDutyPct")]
    public int FailsafeDutyPct { get; set; } = 60;

    [JsonPropertyName("failsafeTimeoutSec")]
    public int FailsafeTimeoutSec { get; set; } = 10;

    [JsonPropertyName("manualDutyPct")]
    public int ManualDutyPct { get; set; } = 50;

    [JsonPropertyName("curve")]
    public List<CurvePointDto> Curve { get; set; } = new()
    {
        new() { TempC = 35, DutyPct = 0 },
        new() { TempC = 50, DutyPct = 25 },
        new() { TempC = 65, DutyPct = 55 },
        new() { TempC = 78, DutyPct = 85 },
        new() { TempC = 85, DutyPct = 100 }
    };
}

public sealed class StatusDto
{
    [JsonPropertyName("device")]
    public string Device { get; set; } = string.Empty;

    [JsonPropertyName("fwVersion")]
    public string FwVersion { get; set; } = string.Empty;

    [JsonPropertyName("uptimeSec")]
    public long UptimeSec { get; set; }

    [JsonPropertyName("rssiDbm")]
    public int RssiDbm { get; set; }

    [JsonPropertyName("wifiMode")]
    public string WifiMode { get; set; } = "ap";

    [JsonPropertyName("ip")]
    public string Ip { get; set; } = string.Empty;

    [JsonPropertyName("mode")]
    public string Mode { get; set; } = "auto";

    [JsonPropertyName("failsafeActive")]
    public bool FailsafeActive { get; set; }

    [JsonPropertyName("gpuTempC")]
    public float? GpuTempC { get; set; }

    [JsonPropertyName("cpuTempC")]
    public float? CpuTempC { get; set; }

    [JsonPropertyName("targetDutyPct")]
    public int TargetDutyPct { get; set; }

    [JsonPropertyName("appliedDutyPct")]
    public int AppliedDutyPct { get; set; }

    [JsonPropertyName("rpm")]
    public int Rpm { get; set; }

    [JsonPropertyName("lastTelemetryAgeMs")]
    public long LastTelemetryAgeMs { get; set; }
}

public sealed class ClientSettings
{
    public ConnectionMode ConnectionMode { get; set; } = ConnectionMode.Serial;
    public string Host { get; set; } = "razercool.local";
    public string ApiToken { get; set; } = string.Empty;
    public string SerialPort { get; set; } = string.Empty;
    public int SerialBaud { get; set; } = 115200;
    public int PollIntervalMs { get; set; } = 1500;
    public int HistoryMinutes { get; set; } = 60;
}

public sealed class TelemetrySample
{
    public float? GpuTempC { get; init; }
    public float? CpuTempC { get; init; }
    public int? DutyPct { get; init; }
    public int? Rpm { get; init; }
}

public sealed class WifiNetworkDto
{
    [JsonPropertyName("ssid")]
    public string Ssid { get; set; } = string.Empty;

    [JsonPropertyName("rssi")]
    public int Rssi { get; set; }

    [JsonPropertyName("secured")]
    public bool Secured { get; set; }
}

public sealed class WifiStatusDto
{
    [JsonPropertyName("ssid")]
    public string Ssid { get; set; } = string.Empty;

    [JsonPropertyName("hasPassword")]
    public bool HasPassword { get; set; }

    [JsonPropertyName("useStaticIp")]
    public bool UseStaticIp { get; set; }

    [JsonPropertyName("ip")]
    public string Ip { get; set; } = string.Empty;

    [JsonPropertyName("gateway")]
    public string Gateway { get; set; } = string.Empty;

    [JsonPropertyName("subnet")]
    public string Subnet { get; set; } = "255.255.255.0";

    [JsonPropertyName("dns")]
    public string Dns { get; set; } = string.Empty;

    [JsonPropertyName("connected")]
    public bool Connected { get; set; }

    [JsonPropertyName("rssiDbm")]
    public int RssiDbm { get; set; }
}

public sealed class WifiConfigRequest
{
    [JsonPropertyName("ssid")]
    public string Ssid { get; set; } = string.Empty;

    [JsonPropertyName("password")]
    public string Password { get; set; } = string.Empty;

    [JsonPropertyName("useStaticIp")]
    public bool UseStaticIp { get; set; }

    [JsonPropertyName("ip")]
    public string Ip { get; set; } = string.Empty;

    [JsonPropertyName("gateway")]
    public string Gateway { get; set; } = string.Empty;

    [JsonPropertyName("subnet")]
    public string Subnet { get; set; } = "255.255.255.0";

    [JsonPropertyName("dns")]
    public string Dns { get; set; } = string.Empty;
}

public static class DutyScale
{
    /// <summary>
    /// 0% -> 0% (apagado), 1% -> minDutyPct (40% por defecto), 100% -> 100%.
    /// </summary>
    public static int MapLogicalToHardware(int logicalDuty, int minDutyPct)
    {
        if (logicalDuty <= 0) return 0;
        var clamped = Math.Clamp(logicalDuty, 1, 100);
        var minPct = Math.Clamp(minDutyPct, 0, 99);
        var scaled = minPct + ((clamped - 1) * (100 - minPct)) / 99.0;
        return Math.Clamp((int)Math.Round(scaled), 0, 100);
    }

    /// <summary>
    /// Inversa: convierte el PWM real (ej. 58%) a la escala lógica del gráfico/slider (ej. 29%).
    /// </summary>
    public static int MapHardwareToLogical(int hwDuty, int minDutyPct)
    {
        if (hwDuty <= 0) return 0;
        var minPct = Math.Clamp(minDutyPct, 0, 99);
        if (hwDuty <= minPct) return 1;
        var scaled = 1 + ((hwDuty - minPct) * 99.0) / (100 - minPct);
        return Math.Clamp((int)Math.Round(scaled), 1, 100);
    }
}
