# AI Buddy API 2.20 · 手机连接应用热点

SDK 2026.12.21.1 统一构建 API 2.20、格式 1 的 XApp，配套系统 2.0.56。旧包仍按各自声明的 API 校验。独立热点原有接口及限制见 [API 2.19](api-2.19.md)。只在使用热点时申请 `WIFI_HOTSPOT`（16384）。打开系统 Wi-Fi 开关，先释放 STA、BLE 和 ESP-NOW。热点不提供互联网接入。

## 新接口

- `x622_hotspot_start_ex(path, path_bytes, &info, sizeof(info), flags)` 返回 0 时读取本次连接信息。失败时不要展示旧的密码和二维码。传 0 沿用手动访问方式。
- `x622_hotspot_clients()` 返回 0 或 1，负值表示错误。建议每 250 毫秒查询一次，仅在变化时重绘。连接成功不代表已经访问网页。

| 可组合标志 | 行为 |
|---|---|
| `X622_HOTSPOT_PORTAL` | 提供热点本地 DNS 和网页引导。部分手机仍需点击通知或手动访问。 |
| `X622_HOTSPOT_NUMERIC_PIN` | 每次生成新的八位数字 WPA2 密码。按字符串保留开头的零，适合短时手输。默认仍为十二位字母数字密码。 |
| `X622_HOTSPOT_WAIT_FOR_IP` | 只统计本次关联后已由热点 DHCP 分配 IPv4 的手机。手填静态地址不会触发变更。 |

## 示例

\`\`\`c
static x622_hotspot_info_t info;
static int start_phone_page(void) {
    return x622_hotspot_start_ex("index.html", 10, &info, sizeof(info),
        X622_HOTSPOT_PORTAL | X622_HOTSPOT_NUMERIC_PIN | X622_HOTSPOT_WAIT_FOR_IP);
}
\`\`\`

启动成功后显示入网信息。采用双二维码时，等连接计数变为 1 再显示网页码及本地 IPv4 地址。手机断开后恢复入网码。不要记录密码或二维码内容。继续在 tick 内处理请求，退出时调用 `x622_hotspot_stop()`。示例通过文本显示连接状态与地址。

[可构建的完整示例](../examples/hotspot/main.c) · [接口声明](../sdk/xapp/x622_xapp.h) · [标志和结构](../sdk/xapp/x622_hotspot.h) · [机器索引](../api.json)
