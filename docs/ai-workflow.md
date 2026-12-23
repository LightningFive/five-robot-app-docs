# AI 开发 XApp：自动工作流

用 GitHub/Gitee 的 `main`，在 SDK 根目录运行 Python 3.10+。旧标签 `sdk-2026.12.21.1` 无配图检查。[一句话提示词](xapp-prompt.txt)

模板和打包器统一生成 API 2.20 的 XApp，安装前确认固件支持 API 2.20。[API 契约](api-2.20.md) · [历史归档](sdk-archive.md)

## 常规只做两步

1. 选最接近的模板和实际能力，一次准备：

```sh
python tools/workflow.py prepare --app work/my-app --id my-app --name "My App" --name-zh "应用" --template native-ui --capabilities ui --inline-context
```

用 `context_text` 查实际接口，用 `editable_files` 定位源码。中文名缺字时由工具准备字体。保留模板的启动松手、退出、首屏与清理。可选能力为 ui/gfx/audio/http/net/ble/opus/stream/tracker/signal/datagram/crypto/gateway/hotspot/storage/device。

一次写全业务和最坏分支测试。AI 须按需求原创两张 PNG，风格统一，禁止占位图。

- `launcher/icon.png` 为 64×64 应用图标，替换模板，缩到 32×32 仍清晰。
- `marketing/cover.png` 为 1200×800 官网宣传图，独立构图展示真实玩法或功能，不放大图标充数。

2. 编写完成后，一次交付：

```sh
python tools/workflow.py build --app work/my-app --with-artwork
```

交付 .xapp、两张独立原图、源码和报告。缺图须补齐，不能跳过检查。

有源码时可用 [run --with-artwork](workflow-automation.md)。工具不调用模型，例行步骤不另起 Agent。

## 每个 APP 都必须保留

- 只修改当前 APP；不编造 API，不擅改固件/API/分区，不自动安装或烧录。
- 离线完整首屏、启动松手、中键动作、左键返回；所有状态都能退出。接口错误、异步停止和迟到结果须处理。
- 有界回调；按时间推进非线性动效；静态文字与纹理复用，不能每帧重载或无变化全屏刷新。
- 中文 UI 优先 HarmonyOS Sans SC；禁止 Noto Sans SC 及其别名，不得缺字时静默回退。具体字体规则由 context 的 GFX-10 提供。
- 同时计算 WASM、UI、音频、Wi-Fi/TLS 的峰值和连续块；Flash 不是 RAM。不开关证书验证来掩盖联网问题，不抢系统声音。
- 内存不足时清理已取得的资源，保留左键返回。按[内存配置](memory-profile.md)验证最重负载和失败恢复。
- Wi-Fi 与 BLE 共存选 `ble,http` 或 `ble,net`。见[无线共存指南](wifi-ble-coexist.md)。
- 连接路由器时显式调用 `x622_wifi_start()`。WSS、HTTP/WS 自定义头和双向 Opus 见 [API 2.17 合同](api-2.17.md)。AMBE 默认关闭。
- 手机直连和本地网页使用 `hotspot` 能力，由应用显式启动和关闭热点。申请 `WIFI_HOTSPOT`。需引导手机打开网页时使用 `hotspot_start_ex`，等待手机取得地址后再从入网码切换到网页码，保留手动访问地址。[API 2.20 契约](api-2.20.md)
- `stream` 的 PCM 导入最低 API 2.7 仍保留：16 kHz 采集／播放不变；8 kHz 仅 API 2.16 播放可用，不能按导入名的最低版本放行旧固件。按真实输入速率配置，不为原生 8 kHz 源额外升采样。详见 context 的 IO-08。
- 遵守用户的视觉和功能需求；按最坏分支编写有意义的业务测试，不能只改模板名称就宣称完成。
- `candidate` 只表示候选包。静态、主机、最终 WASM 与实机分别记录，缺少的运行/预览/实机项保持未测。交付简要写明版本、按键、已测与限制。

完整规则保存在[规则库](ai-reference.md)，按能力或具体错误查阅，不再默认全读。用户明确要求的步骤和授权优先。
