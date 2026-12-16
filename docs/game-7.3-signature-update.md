# 7.3.0 区服签名核验

国服样本 `YuanShen.exe` 的 SHA-256 为 `b77b586ddc5d69ec7f1f70db3c44dcf18fe2a59842f7277427215a4c99f7645e`。国际服样本 `GenshinImpact.exe` 的 SHA-256 为 `c4710d789c15879e99c9239d96ed2b8f78fe4d500bfac5e626e50dc63de8b7dc`。通过 IDA 检查，并结合 7.2 和 7.3 国服离线类型、方法表与调用关系核对函数身份。地址均为 RVA。

## 2026-12-16 国服功能修正

| 功能 | 本次修正及证据 |
|---|---|
| 队伍进度 | 使用用户确认的 `OpenTeam=0xF7E31C0`、`OpenTeamPageAccordingly=0xF7CA5B0`、`CheckCanEnter=0x100B16D0`。7.3 转储分别为无参静态方法和单 bool 静态方法；检查通过后调用后者 `(false)`，不再调用原函数重走进度流程。 |
| 凯瑟琳重定向 | 源入口改为 `GNMMNOFCNOF` 中的 `0x82683B0`，所属类持有 `MonoAdventureHandbookPage`。函数调用 `0xF30A110` 创建地图上下文，传入来源值 `9`，随后调用 UI 开页 `0xE913820`；对应 7.2 冒险之证入口 `0xB930600` 的行为。`0x9220C70` 仅作为弹窗调用目标，两个地址不再相等，因此恢复入口挂钩与构造函数捕获。 |
| 任务横幅 | 地图控制器 `DGNHJEHGLBO` 的页面字段 `+0x2C0` 指向 `MonoInLevelMapPage`；后者 `_questBannerGroup` 为 `+0xC8`。SetupView 后隐藏该对象，取代国服失效的场景路径。 |
| 派蒙出现 | 路径未命中时仍尝试出现。国服通过 `ActorManager.GetGlobalActor()` 取得调用实例，详见下文。 |
| 去雾 | `UnityEngine.MHYGraphics.set_enableFogRendering(bool)` 的托管包装 `0x150DFFC0` 跳至原生入口 `0x4EBE00`，该入口规范化 bool 后跳至 `0x1523890`。改为直接扫描原生 setter，不再把旧 CALL 位置解析为目标。 |

五条有关签名（含 CheckCanEnter）在所给国服可执行文件的可执行节均唯一命中上述地址。此项是静态验证。Release x64 已通过解决方案上下文构建；没有启动或注入游戏进行验证。

离线复查工具：`scripts/il2cpp-review.py`，依赖 `pefile`、`capstone`；支持按 RVA 导出方法反汇编、所属类和候选相对调用引用。引用搜索按 E8/E9 字节筛选，需要结合反汇编排除指令中间的假命中；缺少引用不代表没有委托或虚调用。示例：

```powershell
python scripts/il2cpp-review.py "$env:TEMP/il2cpp-73-ida-review/YuanShen.exe" "$env:TEMP/il2cpp-73-static-fields/dump.cs" asm 0x82683B0
```

7.2 语义参考保存在用户提供的 `il2cpp-72-static-reference/dump.cs`；7.3 类型证据来自已有的 `il2cpp-73-static-fields/dump.cs`。IDA 会话打开请求未返回，本次函数证据由 PE 磁盘代码和上述转储读取获得。

---

## 国服派蒙调用链复查

上一版改动后，用户实测派蒙仍未显示。7.2 转储中 `BaseActor.AvatarPaimonAppear` 和 `AvatarPaimonDisappear` 分别是 `0x13E81730` 和 `0x13E98480`，7.3 分别是 `0xFD532E0` 和 `0xFD53FC0`。现有两条 7.3 国服签名均唯一命中。游戏调用点 `0x85862FF` 和 `0x8586BA5` 从 `LuaTask._actor (+0x58)` 取调用实例，出现函数内部自行调用 `GetPaimonEntity()`。上一版使用 `ActorManager.GetActor(paimonEntity)` 作为调用前置条件，有可能在进入出现函数之前就返回。

国服现在扫描 `0x828E178` 的调用序列，从中解析管理器表、ActorManager 字段 `+0x6970` 和 `GetGlobalActor` 调用目标 `0xD16BF50`。后者在 7.2 转储中对应 `0xFEDF590`。新签名在国服样本代码节中唯一命中，Release x64 构建通过，游戏效果待复测。开启 DebugMode 后可查看 `DisplayPaimon: ActorManager table=...` 和 `DisplayPaimon: triggering AvatarPaimonAppear (actor=...)`。

## 已核对的目标

下表为国服磁盘代码上的匹配位置。以 CALL 开头的签名还需解析相对目标。唯一命中只能说明字节唯一，无法单独证明函数身份。

| 原变量 | 匹配 RVA | 核对依据 |
|---|---|---|
| `SetUIDPattern` | `0xB305CE0` | `MonoUIWaterMask.SetUID(uint)`，调用 AddWatermark |
| `ShowOneDamageTextExPattern` | `0xFDD2F40` | `MonoParticleDamageTextContainer.ShowOneDamageText`，按新参数列表调整转发 |
| `OpenTeamPattern` | `0xF7CB130` | `ActorUtils.ShowTeamPage` 尾跳至此，参数顺序为 bool、uint、Action |
| `OpenTeamPageAccordinglyPattern` | `0xFD33110` | `ActorUtils.ShowTeamPage` 包装入口，调整参数顺序后跳至 OpenTeam |
| `AvatarPaimonAppearPattern` / `AvatarPaimonDisappearPattern` | `0xFD532E0` / `0xFD53FC0` | `BaseActor` 中同名方法 |
| `SetTextPattern` | `0x151A6040` | `UnityEngine.UI.Text.set_text` |
| `GameUpdatePattern` | `0x14A71E10` | `MainThreadDispatcher.Update` |
| `SetupPlayerProfilePagePattern` | `0x80D6170` | 调用资料页对象的多个初始化函数和玩家 ID 获取逻辑 |
| `SetupPaimonConfigPattern` | `0x80D2E90` | 由上述 SetupView 调用，包含配置列表读取及初始化 |
| 三条输入切换签名 | `0xD7E11DD` / `0xD7F2D30` / `0xD7F2EAC` | 触屏、键鼠、手柄调用同一实例方法，分别传入设备类型 |
| `FindGameObjectPattern` / `GetNamePattern` | `0x4CA590` / `0x4CEF20` | Unity 托管包装入口跳转至对应原生实现 |
| `SetActivePattern` / `IsActivePattern` | `0x4C95C0` / `0x4D37A0` | 原生激活状态读写字段对应 |
| `SetFovPattern` / `GetComponentPattern` | `0x1514310` / `0x4CABC0` | 对应 Unity 原生调用链 |
| `SetupQuestBannerPattern` | `0x1013B0E0` | 地图控制器 SetupView；隐藏操作改为按场景路径查找横幅，避免依赖区服字段偏移 |
| `InLevelClockPageOkButtonClickedPattern` | `0xD072370` | 时钟控制器的确认委托，按状态分派至两个调整分支 |
| `InLevelClockPageCloseButtonClickedPattern` | `0xD074060` | 时钟控制器的取消委托 |
| `InLevelClockPageClosePagePattern` | `0xD0723F0` | 控制器 ClosePage；确认后使用此入口关闭页面 |
| `ActorManagerAccessPattern` / `GetPaimonEntityPattern` / `GetActorByEntityPattern` | `0xFD44D5C` / `0xFD319E0` / `0xD1731E0` | 从 ActorManager 获取派蒙实体对应的 BaseActor |
| `SetupResinListPattern` | `0xD5C7510` | `BCAOCJBMLHA.NHGAHFKHGIG` 清空并填充列表，字段从指令读取，国服为 `+0x238` |
| `FastSkipTalkPattern` | `0x8FA51F0` | 对话条件检查调用 Unity 时间函数，`ucomiss` 后的短 `jbe` 为 `+0x29` |
| `CraftEntryPartnerPattern` | `0x9570D00` | 按页面名创建合成页上下文 |
| `EventCameraMovePattern` | `0xCD8EA80` | 与 7.2 `0xC539020` 的事件处理方法所属类型结构对应，均调用同类相机处理与分派方法 |
| `PlayerPerspectivePattern` | `0x9BBDE30` | 与 7.2 `0x9DD2C90` 的所属类型及布尔参数对应，均更新状态并调用同类过渡方法 |
| `PlayerDiveMosaicPattern` / `DisplayEffectPattern` | `0x8F3E350` / `0xC925880` | 与 7.2 的调用方和效果方法对应，均有八处效果调用；补丁定位限制在调用方函数范围内 |
| `CraftEntryPattern` | `0x8F9EFD0` | 与 7.2 `0x135572F0` 同属地图来源上下文，按来源数据打开页面，由同类事件分派调用 |
| `CheckCanEnterPattern` | `0x100B16D0` | 与 7.2 `0x8A562C0` 均检查当前角色并调用 `Miscs.CanChangeAvatarEntity` |
| `CheckCanOpenMapPattern` | `0x8F9CDE0` | 与 7.2 `0x13558130` 均为地图来源上下文的阻止检查，调用方包含地图打开路径。作用范围限于该上下文 |

帧率、雾效、UI 水印和探索入口的现有签名在样本上各命中一次，仍需运行验证其业务行为。水印签名对应 `EHHKFENGJFD.ODKADCNOBFC(string, bool)`，其调用方包括字符串水印包装方法。凯瑟琳开窗方法 `0x9220C70` 创建含 `MonoTakeDailyConfirmDialog` 字段的上下文，构造函数 `0x92222B0` 属于调用该方法的管理类。该方法同时作为 7.3 的重定向入口，接收索引并返回布尔值，已按此调用约定挂钩。调用链中尚未找到与旧版完全对应的无参入口，行为仍需实测。

## 排除和待定位

- 旧的任务横幅候选 `0xC061BA0` 和 `0xC343CA0` 已排除。新签名挂在地图控制器的 SetupView，使用页面对象中的横幅字段。
- `CraftEntryPartnerPattern` 原候选 `0xF3263C0` 是地图标记方法，参数与调用方不符，已清空匹配。
- 视角候选 `0x88701F0` 属于活动页面，已排除。潜水效果通过 7.2 和 7.3 的八处调用及对应参数核对。
- 地图检查 `0x8F9CDE0` 对应地图来源上下文，尚未证明它是全局地图检查。进队检查 `0x100B16D0` 同时被角色切换逻辑使用，挂钩后的实际影响仍需游戏内验证。
- 时钟页的绑定方法 `0xD073E70` 通过元数据缓存引用确认和取消委托。确认委托 `0xD072370` 分派到不同的时间调整分支。取消委托 `0xD074060` 与 ClosePage 有不同语义。
- 派蒙出现函数的国服实例来源已更新，见上面的调用链复查。
- 合成页工厂的页面名分派已对应到 `JHCAJGEAIJC`。来源点击入口已通过跨版本所属类型与调用关系定位，重定向的具体界面行为仍需游戏内验证。主动打开合成页会先执行进队条件检查。
- 树脂列表由控制器重建，元素是两个 32 位字段。过滤在重建后执行，保留数组容量并更新列表长度和版本。实际奖励界面效果尚未实测。
- 快速对话已定位短跳转，补丁按指令长度处理短跳和近跳。该功能可暂缓使用，尚未在游戏内验证。

## 核验范围

国际服备用签名在 `GenshinImpact.exe` 上的唯一匹配包括派蒙访问入口 `0xFD38CFC` / `0xFD223F0`、横幅 SetupView `0xE8D7310`、设备切换 `0xD7F539D` / `0xD7F5240` / `0xD7E088C`、时钟确认与取消 `0xD063910` / `0x7C57F20`、潜水效果调用方 `0x8F3BED0`、合成页工厂 `0x957D210`、探索页入口 `0x958B430` 和凯瑟琳入口 `0x92150E0`。这些备用特征码沿用现有 `Oversea` 命名约定。

按各客户端实际选择的签名核验，国服和国际服各有 45 条启用中的签名唯一命中。凯瑟琳入口与弹窗入口在 7.3 合并为同一方法，构造函数挂钩因此未启用。唯一命中不能单独证明业务行为正确。Release x64 完整重编译已通过，两个客户端均未进行游戏内验证。

本次仅进行静态分析和编译检查。维护期间没有可用的动态转储或游戏内验证结果。
