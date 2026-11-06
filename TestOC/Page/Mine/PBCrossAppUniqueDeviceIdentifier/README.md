# 跨 App 统一设备标识接入示例

本目录是 `PBCrossAppUniqueDeviceIdentifier` 在 TestOC 中的接入示例。页面入口：

> TestOC → 我的 → `PBUniqueIdentifierTestController` → `PBCrossAppUniqueDeviceIdentifierController`（进入后页面标题为“跨 App 身份与归因”）

## 集成方式

SDK 位于仓库根目录 `PBCrossAppUniqueDeviceIdentifier/`，已通过 CocoaPods 本地路径接入 TestOC：

```ruby
pod 'PBCrossAppUniqueDeviceIdentifier', :path => './PBCrossAppUniqueDeviceIdentifier'
```

示例页只依赖公开头文件：

```objc
#import <PBCrossAppUniqueDeviceIdentifier/PBCrossAppUniqueDeviceIdentifier.h>
```

如果改用源码直接加入工程，请把 `PBCrossAppUniqueDeviceIdentifier/Sources/**` 加入 target，并把 `Sources/Public` 等目录加入 Header Search Paths。

## Demo 做了什么

| 区域 | 内容 |
| --- | --- |
| 身份概览 | 当前版本指纹、上一版本指纹、服务端 VID、来源与生成时间 |
| 设备属性 | CAID API v1.15 的 14 个字段 + 屏幕/CPU/IDFV/IDFA MD5 等扩展，并标注是否参与当前/兼容版本指纹 |
| 验证操作 | 模拟请求并保存 VID、加载、强制刷新、复制身份 JSON、复制 Device JSON、复制 Device.ext、跨公司匹配、清除身份 |
| 广告请求示例 | `Device.ext` 预览与 `trackingParameters` 预览，点击可复制 |

页面使用固定 Demo salt：`testoc-crossapp-demo-salt`；关闭远端服务、允许读取已授权 IDFA、打开旧版 `caid`/`caid_info` 输出。

## 接入示例：请求、保存和读取 VID

等待页面加载完成，点击“验证操作”中的“模拟请求并保存 VID”。示例延迟约 0.8 秒，每次生成一个随机 UUID 作为 VID，响应格式如下：

```json
{"vid":"随机生成的 UUID 字符串"}
```

`requestAndStoreMockVID` 演示宿主收到业务接口响应后的接入方式：

```objc
// 在业务请求成功回调中取得并校验服务端返回的 VID。
NSString *vid = [response[@"vid"] isKindOfClass:NSString.class] ? response[@"vid"] : nil;
if (vid.length == 0) { return; }
PBCrossAppUniqueDeviceIdentifierManager *manager =
    [PBCrossAppUniqueDeviceIdentifierManager sharedManager];

// 保存至 SDK 的 Keychain；失败时保留原值，处理错误后重试。
if (![manager setServerIssuedSharedID:vid]) {
    return;
}

// 保存成功使旧身份缓存失效；重新加载快照用于页面和广告输出。
[manager loadIdentityWithCompletion:^(PBCrossIdentity *identity, NSError *error) {
    if (error || !identity) { return; }
    NSLog(@"VID = %@", identity.sharedID);
}];

// 仅需读取已保存 VID 时也可使用：manager.sharedID。
```

保存后，“服务端 VID”展示本次返回的随机值，身份来源包含 `server`；身份 JSON/Device.ext 的 `shared_id` 和监测参数 `pb_shared_id` 均使用该值。普通刷新、重新进入页面或重启 App 后，继续从 Keychain 读取已保存值；再次点击模拟请求会生成并保存新的 VID。清除本地身份后 VID 为空，可再次点击模拟请求申请一个新示例值。

假请求位于 `requestMockVIDWithCompletion:`，没有真实网络访问。正式接入时，将该方法替换为业务 VID 请求，并校验响应、处理超时和授权，回调切到主线程；继续使用上述 SDK 保存、读取接口。随机值由 Demo 的假请求生成，仅用于演示 SDK 接入，不提供服务端设备匹配和幂等发号能力。该业务接口与 SDK 的 CAID 兼容版本化 `remote` 服务相互独立，无需打开 `remoteConfiguration.enabled`。

## 跨公司匹配验证

点击“验证跨公司匹配”会：

1. 用 `PBCrossAdRequestAdapter` 生成拼多多 Device.ext；
2. 把 `ext.pb_cross_app` 还原为 `PBCrossIdentity`；
3. 运行 `PBCrossIdentityMatcher`：
   - 第一组保留已有 `shared_id`；有 VID 时命中 `shared_identifier`，无 VID 时命中版本指纹；
   - 第二组清空 `shared_id`，预期命中 `versioned_identifier`（当前/上一版本指纹）。

这是同一份数据的序列化自测，只验证 JSON 往返和匹配器，不能证明真实跨 App 识别准确率。

## 运行与验证

1. 在仓库根目录执行 `pod install`（本示例已接入）。若 CocoaPods 报 Ruby `Unicode Normalization` 错误，请先执行 `export LANG=en_US.UTF-8`；
2. 打开 `TestOC.xcworkspace`，运行 `TestOC` scheme；
3. 从“我的”进入 `PBUniqueIdentifierTestController`，再选择 `PBCrossAppUniqueDeviceIdentifierController`，打开“跨 App 身份与归因”；
4. 等待加载完成后：
   - 点击“模拟请求并保存 VID”，在身份概览确认随机 VID 和 `server` 来源；
   - 点击 ID/属性可复制；
   - 点击“复制 Device JSON”可查看拼多多 Device 对象；
   - 点击“验证跨公司匹配”查看匹配原因和置信度；
   - 点击“清除本地身份”后重新加载，VID 保持为空，指纹按当前属性重新计算。

## 注意事项

- 当前版本指纹包含 `bootTimeInSec`，设备重启后会轮换；已保存的服务端 VID 不随重启变化。
- 同 Team 跨 App 共享需要在两个 App 中配置相同的 Keychain Access Group 及对应 entitlement；App Group 可选，配置时必须搭配共享 Keychain。示例未配置共享组，使用异步假请求演示 VID 接入；无已有 VID 时页面引导点击“模拟请求并保存 VID”。
- `sharedID` 仅从 Keychain `pb_server_shared_id` 读取服务端 VID，不生成或读取旧 `pb_shared_id`。业务获得 VID 后调用 `setServerIssuedSharedID:` 保存；没有 VID 时 JSON/ext 和监测参数省略对应字段。VID 不写入 NSUserDefaults 镜像；NSUserDefaults 仅保存可选远端缓存，App Group 可共享该缓存。系统更新时间历史及 `last_update_time` 输出已移除，当前 `sysFileTime` 采集和指纹计算保留。
- Demo 不发送网络请求、不主动请求 ATT；正式接入时如需 IDFA，请链接 `AdSupport`/`AppTrackingTransparency` 并完成授权。
- 正式跨公司接入必须统一 salt、算法版本、字段集和采集开关；该 salt 仅为演示。
- 该页面会修改 SDK 的全局配置（salt 等），仅用于 Demo；正式 App 建议在启动阶段统一配置一次。
