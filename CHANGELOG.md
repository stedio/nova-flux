# v1.0.0 — First Stable Release / 首个稳定版

## Multi-frame photography / 多帧合成
- NR in P/A/S/M; Fixed, Handheld and Background Digital ND in A mode.
- Motion-vector calibration (X ×2, Y ×1), first-frame discard and confidence-driven frame retention on Handheld and Background.
- Background motion veto prioritizes stationary texture.
- NR/Fixed 2/4/6; Handheld/Background 2/4/5 retained-frame targets; compatible JPEG/electronic-shutter conditions apply.

## Exposure / 曝光
- Photo Auto ISO ceiling and focal-length-based adaptive minimum shutter.
- Automatic/manual stabilization compensation.

## Film / 胶卷
- Curated 50-film catalog, seven categories, distinct bilingual descriptions.
- Memory-efficient, code-driven film canister icons: shared graphic template, dynamic palettes and film labels / 代码驱动胶卷图标，共享图形模板，动态配色与名称，减少重复位图资源。
- Favorites and edit-parameter migration; unchanged custom LUT capacity.

## Dual grain engines / 双颗粒引擎
- Native grain by default: uses the camera's existing engine for rendering efficiency and compatibility with burst and RAW+JPEG; grain affects JPEG, not RAW.
- xwx/NOVA software grain operates independently. With Native selected, watermark, vignette, HDF or Cool Edge triggers automatic software-grain routing and matching strength mapping (Dynamic: fine-low with exposure/ISO scaling). The saved preference is preserved; no double grain.
- 默认原厂颗粒，优先渲染效率与连拍、RAW+JPEG 兼容；xwx 颗粒独立运作。开启水印、暗角、HDF 或冷边时自动切换到 xwx 颗粒并映射强度，动态颗粒使用细颗粒低强度与曝光/ISO 缩放。关闭相关后处理后恢复原厂路径，保留设置，不叠加颗粒。

## Miscellaneous / 杂项
- Bilingual typography and icon refinement; antialiased switches and icons; consistent focus and disabled states.
- Redesigned capture illustrations, Film Shelf spacing, title/description sizes and line wrapping.
- Minimal HUD NR/ND frame count, spacing and stability status visibility.
- Fixed NOVA menu inactivity handover and minimal HUD blocking suspend; retained FLUX suspend/resume recovery.
- Fixed missing/clipped recording timer seconds / 修复录像计时秒数显示。
- Disabled incompatible multi-frame options on mechanical shutter; removed experimental Valley Shutter and unused diagnostics.
- 中英文菜单及字体统一、抗锯齿、选择框与灰显状态优化；调整胶卷架及拍摄示意图；极简 HUD 帧数与间距优化；修复菜单和极简 HUD 引起的休眠问题；保留 FLUX 恢复机制；移除波谷快门及多余诊断。

## Known limitations and issues / 已知限制与问题

- Multi-frame NR and Digital ND apply LUT only; other film effects are disabled for composite output. / 多帧合成仅应用 LUT，其他胶片效果默认关闭。
- After changing xwx post-processing settings (e.g. JPEG vignette), the first photo may occasionally lack the configured effects. Still under investigation. / 修改 xwx 后处理设置（如 JPEG 暗角）后，首张照片偶发未应用已设置的效果，仍在排查。

## Technical status / 技术状态
- RC2.4 and v1.0.0 Clean: field-tested by the user; all 9 software gates PASS. Clean removes diagnostic-only code and SD diagnostic outputs.
- No new RAM reservation or Flash modification. 455,056 B used / 552,960 B reserved; 97,904 B remaining.
- This is a draft for review, not a public release or license clearance.
- Final label-only build: Stability Meter / 稳定度显示; all nine software gates PASS. Previous Clean binary field-tested; final label-only binary not separately field-tested.
