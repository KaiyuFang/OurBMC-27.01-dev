# ourbmc-2607 补丁 → openbmc master 迁移比对

比对基线：
- 我们的树：`~/ourbmc-2607`（OurBMC-26.07，基于 OpenBMC 2.18.0）
- 上游树：`~/openbmc`（master，bitbake 2.19.1，wrynose 系列）
- 方法：对每个补丁在对应上游仓库的 master SRCREV 源码树上跑 `git apply --check`，冲突的再按补丁里的功能标识去上游源码里搜，判断是"上游已实现"还是"仅上下文漂移"。

上游源码树（SRCREV 取自 `~/openbmc` 的 recipe）：
| recipe | 上游 SRCREV | 本地树 |
|---|---|---|
| dbus-sensors | ce706f06 | /tmp/chk-dbus-sensors |
| entity-manager | 3c0435d7 | /tmp/chk-entity-manager |
| phosphor-host-postd | d3a3fb88 | /tmp/chk-phosphor-host-postd |
| phosphor-state-manager | f10b56ee | /tmp/chk-phosphor-state-manager |
| phosphor-user-manager | 27ff229b | /tmp/chk-phosphor-user-manager |
| smbios-mdr | d8e6f47f | /tmp/chk-smbios-mdr |
| libcper | f4dd7000 | /tmp/c2-libcper |
| obmc-ikvm | a4ba6fbc | /tmp/c2-obmc-ikvm |
| phosphor-ipmi-net | 1d6c85f0 | master build sources |
| pldm | dfb79e88 | /tmp/up-pldm |
| phosphor-ipmi-ipmb | 0953bf99 | 未取到（clone 超时） |
| nss-pam-ldapd | 8ddb983a | 未取到（clone 超时） |

---

## 一、可以原样迁移（git apply --check 通过）

| 补丁 | recipe |
|---|---|
| 0001-IpmbSensor-Added-support-for-system-engine-sensors | dbus-sensors |
| 0003-Adjust-the-fan-and-pwm-associated-properties | dbus-sensors |
| 0005-PSUSensorMain-Check-file-writable-before-creating-pw | dbus-sensors |
| 0001-snoopd-Add-support-for-using-two-port-mode-with-Phyt | phosphor-host-postd |
| 0001-system-Add-parsing-of-the-buildDate-field | smbios-mdr |
| 0004-mdrv2-Cancel-the-entry-point-verification-of-smbios | smbios-mdr |
| 0001-add-operation-recoard-of-ipmi-interface | phosphor-ipmi-net |

共 7 个，直接搬。

---

## 二、上游已实现，可以删除

| 补丁 | 依据 |
|---|---|
| user-manager 0004-json_serializer-handled-corrupted-files | 标了 Backport gerrit 81612；上游 `27ff229b` 已有 `f219665 json_serializer: handled corrupted files` |
| pldm 0001-platform-mc-Sync-upstream-fixes-for-command-size-and | 标了 Backport，引用 gerrit 82515/84260/84134；上游 `dfb79e88` 三个都在：`8d76eb8`、`2965f7d`、`8eedaa6` |
| user-manager 0001-Add-user-passwordExpiration-attribute | 上游已有 `createUser2`（`2a137f4`）、`setPasswordExpirationImpl`、`getDefaultPasswordExpiration`、`c2073aa Read PASS_MAX_DAYS from /etc/login.defs`，以及 `passwordExpiration` D-Bus 属性和 `getspnam_r` 读 `sp_max`。我们的补丁做的是同一件事（CreateUser 带 passwordExpirationDays + chage），已被上游覆盖。**注意**：上游是 `createUser2(userName, createProps)` 的 map 式接口，不是我们补丁里的 `CreateUser(..., int32_t passwordExpirationDays)` 签名，调用方（bmcweb/webui）要跟着改。 |
| user-manager 0003-user-mgr-Harden-PAM-config-parsing-and-enforce-minle | 上游已有 `setPamModuleConfValue`/`getPamModuleConfValue` 和 `minPasswdLenProp = "minlen"`（`876`、`1616` 行），PAM 配置读写和 minlen 都实现了。我们的补丁是给它加整数校验和原子写，属于加固，**建议对照上游新版看是否还需要**——上游函数体里是否已有校验要再确认。 |

---

## 三、冲突，但功能上游没有 → 需要 rebase 后迁移

| 补丁 | 冲突原因 | 上游是否已有该功能 | 处理 |
|---|---|---|---|
| dbus-sensors 0002 FanMain Phytium fan | `src/fan/FanMain.cpp:55` 上下文变了 | 无（上游搜不到 Phytium/phytium） | rebase |
| dbus-sensors 0004 HwmonTemp scmi | `HwmonTempMain.cpp:96` 上下文变了 | 无（上游无 scmi） | rebase |
| dbus-sensors 0006 IpmbSensor CommandData | `Utils.hpp:45` 上下文变了 | 无（上游 IpmbSensor.cpp 无 CommandData） | rebase |
| dbus-sensors 0007 mctp power state binding | `MCTPDeviceRepository.hpp:82` 上下文变了 | 无（上游无 powerState 逻辑） | rebase |
| dbus-sensors 0008 intrusion D-Bus match lifetime | `IntrusionSensorMain.cpp:549` 上下文变了 | 无（上游仍是旧写法） | rebase |
| entity-manager 0001 multi binary FRU | `fru_device.cpp:67` 上下文变了 | 无 | rebase |
| entity-manager 0002 cooling/cooled_by | `docs/associations.md:81` 上下文变了 | 无（上游 topology.cpp 无 FanPort/fanPaths，global.json 无 Fan） | rebase |
| entity-manager 0003 I2C mux bus mapping | `fru_device.cpp:508` 上下文变了 | 无（上游 `getBusFRUs` 仍是 `foundItems = fruAddresses[rootBus]` 旧逻辑，没有把 rootBus 条目搬到 mux bus 的代码） | rebase |
| phosphor-host-postd 0002 boot-monitor | `meson.options:42` 上下文变了 | 无（上游无 monitor/ 目录） | rebase |
| phosphor-host-postd 0003 boot-monitor timestamps | 依赖 0002 新增的文件，上游没有 | 无 | 随 0002 一起 rebase |
| phosphor-state-manager 0001 chassis target service | `chassis_state_manager.cpp:610` 上下文变了 | 无 | rebase |
| phosphor-state-manager 0002 LastStateOn flag file | `discover_system_state.cpp:22` 上下文变了 | 无（上游无 LastStateOn） | rebase |
| phosphor-user-manager 0002 failed login attempts | `user_mgr.hpp:229` 上下文变了 | 部分：上游有 `UserLockedForFailedAttempt` 和 `unlock_time` 处理（`1118-1128`），但我们的补丁新增的是 `userFailedAttempts()` 查询接口，上游没有 | 保留 `userFailedAttempts` 部分，重写 |
| phosphor-user-manager 0005 hostconsole access | `user_mgr.cpp:1410` 上下文变了 | 无（上游无 hostconsole） | rebase |
| smbios-mdr 0002 cache tables | `include/mdrv2.hpp:189` 上下文变了 | 无（上游无 cache 表处理） | rebase |
| smbios-mdr 0003 firmware_inventory type 45 | `include/firmware_inventory.hpp:2` 上下文变了 | 无（上游无 type 45 解析） | rebase |
| libcper 0001 Phytium CPER sections | `Cper.c:221` 上下文变了 | 无（上游 sections 目录无 phytium） | rebase |
| obmc-ikvm 0001 Phytium virtual USB | `ikvm_input.cpp:49` 上下文变了 | 无（上游无 phytium 代码） | rebase |

---

## 四、未验证（上游仓库 clone 超时）

| 补丁 | 说明 |
|---|---|
| phosphor-ipmi-ipmb 0001 Multiple ipmb devices on same bus | 上游 SRCREV 0953bf99，clone 失败。补丁内容是 Phytium 专属功能，倾向保留 rebase |
| nss-pam-ldapd 0001 pam set_ldap_dev parameter | 上游 SRCREV 8ddb983a，clone 失败。倾向保留 rebase |

---

## 五、统计

- 补丁总数（13 个 recipe）：39 个（含之前误报的 gn 3 个，实际 36 个）
- 原样可打：7
- 上游已实现可删：3 个确定（user-manager 0004、pldm 0001、user-manager 0001）+ 1 个待确认（user-manager 0003）
- 需 rebase：18
- 未验证：2

## 六、建议顺序

1. 先删 3 个已实现的（user-manager 0004、pldm 0001、user-manager 0001），并检查 user-manager 0003 是否还需要。
2. 7 个原样可打的直接搬。
3. 18 个 rebase 的按 recipe 分组做，优先 dbus-sensors（5 个）和 entity-manager（3 个）——改动最大、和硬件最相关。
4. 最后处理 2 个未验证的。
