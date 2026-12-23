using System.Net.Http;
using System.Net.Http.Json;
using RazerCool.Desktop.Models;

namespace RazerCool.Desktop.Services;

public sealed class EspHttpClient : IDisposable
{
    private readonly HttpClient _http = new() { Timeout = TimeSpan.FromMilliseconds(2500) };

    private static string NormalizeBaseUrl(string host)
    {
        var trimmed = host.Trim().TrimEnd('/');
        if (trimmed.StartsWith("http://", StringComparison.OrdinalIgnoreCase) ||
            trimmed.StartsWith("https://", StringComparison.OrdinalIgnoreCase))
        {
            return trimmed;
        }
        return $"http://{trimmed}";
    }

    private HttpRequestMessage CreateRequest(HttpMethod method, string url, string apiToken, object? body = null)
    {
        var req = new HttpRequestMessage(method, url);
        if (!string.IsNullOrWhiteSpace(apiToken))
        {
            req.Headers.TryAddWithoutValidation("X-Api-Key", apiToken.Trim());
        }
        if (body is not null)
        {
            req.Content = JsonContent.Create(body);
        }
        return req;
    }

    public async Task<StatusDto> GetStatusAsync(string host, string apiToken)
    {
        var url = $"{NormalizeBaseUrl(host)}/api/v1/status";
        using var req = CreateRequest(HttpMethod.Get, url, apiToken);
        using var resp = await _http.SendAsync(req);
        resp.EnsureSuccessStatusCode();
        return await resp.Content.ReadFromJsonAsync<StatusDto>()
               ?? throw new InvalidOperationException("Respuesta vacía en /status");
    }

    public async Task<ConfigDto> GetConfigAsync(string host, string apiToken)
    {
        var url = $"{NormalizeBaseUrl(host)}/api/v1/config";
        using var req = CreateRequest(HttpMethod.Get, url, apiToken);
        using var resp = await _http.SendAsync(req);
        resp.EnsureSuccessStatusCode();
        return await resp.Content.ReadFromJsonAsync<ConfigDto>()
               ?? throw new InvalidOperationException("Respuesta vacía en /config");
    }

    public async Task<ConfigDto> SaveConfigAsync(string host, string apiToken, ConfigDto cfg)
    {
        var url = $"{NormalizeBaseUrl(host)}/api/v1/config";
        using var req = CreateRequest(HttpMethod.Put, url, apiToken, cfg);
        using var resp = await _http.SendAsync(req);
        resp.EnsureSuccessStatusCode();
        return await resp.Content.ReadFromJsonAsync<ConfigDto>()
               ?? throw new InvalidOperationException("Respuesta vacía en PUT /config");
    }

    public async Task<StatusDto> SetManualDutyAsync(string host, string apiToken, int dutyPct)
    {
        var url = $"{NormalizeBaseUrl(host)}/api/v1/fan/duty";
        using var req = CreateRequest(HttpMethod.Post, url, apiToken, new { dutyPct = Math.Clamp(dutyPct, 0, 100) });
        using var resp = await _http.SendAsync(req);
        resp.EnsureSuccessStatusCode();
        return await resp.Content.ReadFromJsonAsync<StatusDto>()
               ?? throw new InvalidOperationException("Respuesta vacía en /fan/duty");
    }

    public async Task<StatusDto> SendTempsAsync(string host, string apiToken, float? gpuTempC, float? cpuTempC)
    {
        var url = $"{NormalizeBaseUrl(host)}/api/v1/telemetry/temp";
        var body = new Dictionary<string, float>();
        if (gpuTempC.HasValue) body["gpuTempC"] = gpuTempC.Value;
        if (cpuTempC.HasValue) body["cpuTempC"] = cpuTempC.Value;
        using var req = CreateRequest(HttpMethod.Post, url, apiToken, body);
        using var resp = await _http.SendAsync(req);
        resp.EnsureSuccessStatusCode();
        return await resp.Content.ReadFromJsonAsync<StatusDto>()
               ?? throw new InvalidOperationException("Respuesta vacía en /telemetry/temp");
    }

    public async Task<ConfigDto> SetModeAsync(string host, string apiToken, ControlMode mode)
    {
        var cfg = await GetConfigAsync(host, apiToken);
        cfg.Mode = mode == ControlMode.Manual ? "manual" : "auto";
        return await SaveConfigAsync(host, apiToken, cfg);
    }

    public void Dispose() => _http.Dispose();
}
