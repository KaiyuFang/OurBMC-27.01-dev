# ourbmc-2607 补丁 → openbmc master 迁移结果

工作区：`/home/fky/patch-migration/`
- `trees/<repo>/` — 每个仓库的上游 master SRCREV 检出 + rebase 后的提交
- `rebased/<repo>-NN.patch` — 导出的补丁（可 `git am` 到新基线）

上游基线（取自 `~/openbmc` master 的 recipe SRCREV）：
| repo | 上游 SRCREV |
|---|---|
| dbus-sensors | ce706f06 |
| entity-manager | 3c0435d7 |
| phosphor-host-postd | d3a3fb88 |
| phosphor-state-manager | f10b56ee |
| phosphor-user-manager | 27ff229b |
| smbios-mdr | d8e6f47f |
| libcper | f4dd7000 |
| obmc-ikvm | a4ba6fbc |
| phosphor-ipmi-ipmb | 0953bf99 |
| nss-pam-ldapd | 8ddb983a |
| phosphor-ipmi-net | d0e5dc4 |

---

## 一、原样可打（7 个，已直接应用）

| 补丁 | repo | 结果 |
|---|---|---|
| 0001 IpmbSensor system engine sensors | dbus-sensors | APPLIED |
| 0003 fan/pwm associated properties | dbus-sensors | APPLIED |
| 0005 PSUSensorMain pwm writable check | dbus-sensors | APPLIED |
| 0001 snoopd two-port mode | phosphor-host-postd | APPLIED |
| 0001 system buildDate | smbios-mdr | APPLIED |
| 0004 mdrv2 cancel entry point verification | smbios-mdr | APPLIED |
| 0001 ipmi audit record | phosphor-ipmi-net | APPLIED |

## 二、上游已实现，删除（3 个 + 1 个待定）

### user-manager 0001 — 上游已完整覆盖（逐项核对）

我们的 0001 实际含 4 项独立改动，逐项对上游 `27ff229b` 源码核对：

| 项 | 我们的实现 | 上游实现 | 结论 |
|---|---|---|---|
| A. createUser 带 passwordExpirationDays | `createUser(..., int32_t passwordExpirationDays)` + `executeChage(userName, days)` | `createUser2(userName, UserCreateMap)` + `setPasswordExpirationImpl` + `getDefaultPasswordExpiration`（`c2073aa` 读 PASS_MAX_DAYS） | **上游更完整**：支持 map 式属性、默认值、异常回滚（创建失败会 deleteUserImpl） |
| B. parseFaillockForLockout unlock_time=0 | 加 `accountUnlockTimeout() != 0 &&` 条件 | 上游 `unlockTimeoutSecs == 0` 时直接 `return true`（1118-1128 行） | **等价**，上游写法更清晰 |
| C. passwordExpiration() 读 sp_max | `(sp_max + sp_lstchg) * 86400` | `getPasswordExpiration()` 处理 sp_max==-1、sp_lstchg<0、sp_lstchg==0 三种边界，并 `daysToSeconds()` | **上游更健壮**：我们的实现没处理 sp_max=-1（永不过期）会算出负数 |
| D. getUserInfo 加 isLdapUser 参数 | `getUserInfo(userName, bool isLdapUser)` | 上游无此参数 | **上游没有**，但这是给 0005（hostconsole）用的，见下 |

**结论**：A/B/C 三项删掉，用上游。D 项（isLdapUser）上游没有，但它是 0005 的前置——上游的 getUserInfo 走 `isUserExist(userName)` 分支判断本地用户，LDAP 用户走 else 分支。我们的 0005 需要把 hostconsole 加进 LDAP 用户的 UserGroups，所以 D 项要保留（或改成上游的 else 分支里加）。

### user-manager 0004 — Backport，上游已有
- 标 `Upstream-Status: Backport [gerrit 81612]`
- 上游 `27ff229b` 有 commit `f219665 json_serializer: handled corrupted files`
- **删**

### pldm 0001 — Backport，上游已有
- 标 `Upstream-Status: Backport`，引用 gerrit 82515/84260/84134
- 上游 `dfb79e88` 三个都在：`8d76eb8`（getPDRRepositoryInfo 命令大小）、`2965f7d`（重构默认 terminus 名）、`8eedaa6`（空名用默认值）
- **删**

### user-manager 0003 — PAM 加固，上游已等价覆盖
- 我们的：`getPamModuleConfValue` 加整数校验（`std::from_chars`）、`setPamModuleConfValue` 支持追加缺失属性、`minlen` 强制 ≥6
- 上游：`parseUnsignedConfigValue<T>()` 做严格无符号解析（空串、非数字、溢出都抛异常）；`setPamModuleConfValue` 已有 tmp+rename 原子写；`minPasswdLength = 8`（比我们的 6 更严格）
- **删**（上游的 minlen 8 比我们的 6 更严格，且解析校验覆盖了我们的场景）

## 三、冲突但上游没有 → 已全部 rebase（18 个）

### dbus-sensors（5 个）
| 补丁 | 冲突原因 | rebase 处理 |
|---|---|---|
| 0002 FanMain Phytium fan | `FanMain.cpp:55` 上下文变（上游改用 `std::to_array`） | 手工重做 165 行：sensorTypes/enum/compatibleFanTypes + getPhytiumFanIndex/createPwm + index 计算分支 + pwm 块 + enableFanInput 守卫 + polarity |
| 0004 HwmonTemp SCMI | `HwmonTempMain.cpp:96` 上下文变 | 手工重做 25 行：SCMI sensorType（to_array 形式）+ isScmiCfg 判定 + bus/addr 默认 0 |
| 0006 IpmbSensor CommandData | `Utils.hpp:45` 上下文变 | **上游 Utils.hpp 已有 `std::vector<std::uint64_t>`**，只补 IpmbSensor.cpp 的 16 行解析 |
| 0007 mctp power state binding | `MCTPDeviceRepository.hpp:82` 上下文变 | **上游 MCTPReactor 已重写为状态机**，按新架构重做 167 行：const begin/end、PowerState 解析、shouldActivate/isActive 辅助、setupEndpoint/tick 守卫、manage 的 Unmanaged 分支检查、unmanage 清理、updatePowerState、main 回调；补 `<set>`/`<map>` include |
| 0008 intrusion match lifetime | `IntrusionSensorMain.cpp:549` 上下文变 | 上游 `sdbusplus::match` 改为非拷贝，改用 `matches.emplace_back(std::make_unique<sdbusplus::match>(...))` |

### entity-manager（3 个）
| 补丁 | 冲突原因 | rebase 处理 |
|---|---|---|
| 0001 multi binary FRU | `fru_device.cpp:67` 上下文变 | **上游 fru_device 已重构**（`publishFrusOnBus` 拆出、`loadBlocklist` 返回 set），按新结构重做 120 行：whiteListBinName + loadWhiteListBinName + readFruBin + writeFRU 白名单 + publishFrusOnBus 里的白名单循环 + main 加载 |
| 0002 cooling/cooled_by | `docs/associations.md:81` 上下文变 | **上游 topology.cpp 已重写为 AssocName 架构**，按新架构实现：新增 assocCooling/assocCooledBy 对、supportedAssocs 注册、addDownstreamPort 的 FanPort 分支、addBoard 的 cooled_by 分支、global.json 加 Fan、docs 加章节 |
| 0003 I2C mux bus mapping | `fru_device.cpp:508` 上下文变 | 手工重做 34 行：去掉 foundItems 预置和跳过、rootBus 条目搬到 mux bus、findI2CDevices 末尾搬移逻辑 |

### phosphor-host-postd（2 个）
| 补丁 | 冲突原因 | rebase 处理 |
|---|---|---|
| 0002 boot-monitor | `meson.options:42` 上下文变 | 上游 meson 结构兼容，`git apply --reject` 后 4 个新文件 + meson.build/options 全部干净应用 |
| 0003 boot-monitor microseconds | 依赖 0002 新增文件 | 在 0002 之后原样应用成功 |

### phosphor-state-manager（2 个）
| 补丁 | 冲突原因 | rebase 处理 |
|---|---|---|
| 0001 chassis target service | `chassis_state_manager.cpp:610` 上下文变 | 手工重做：transitionTable 成员 + createSystemdTargetTable 填充 + startUnit 改用 transitionTable |
| 0002 LastStateOn flag | `discover_system_state.cpp:22` 上下文变 | 手工重做：LAST_STATE_ON_FLAG_PATH 常量 + `std::filesystem::exists()` 判断（上游已 include filesystem） |

### phosphor-user-manager（2 个）
| 补丁 | 冲突原因 | rebase 处理 |
|---|---|---|
| 0002 failed login attempts | `user_mgr.hpp:229` 上下文变 | **上游已处理 unlockTimeout==0**，只保留 `userFailedAttempts()` 查询接口（user_mgr.cpp/hpp + users.cpp/hpp 共 57 行） |
| 0005 hostconsole access | `user_mgr.cpp:1410` 上下文变 | 手工重做：LDAP 分支 `userPrivilege == "priv-admin"` 时加 `UserGroups={"hostconsole"}` |

### smbios-mdr（2 个）
| 补丁 | 冲突原因 | rebase 处理 |
|---|---|---|
| 0002 cache tables | `include/mdrv2.hpp:189` 上下文变 | 手工重做：提取 cache.hpp/cache.cpp 两个新文件（169+257 行）+ mdrv2.hpp include/成员 + smbios_mdrv2.hpp cacheSuffix + mdrv2.cpp 的 cache 循环和 getTotalSlot + meson.build |
| 0003 firmware_inventory type 45 | `include/firmware_inventory.hpp:2` 上下文变 | 手工重做 81 行：FirmwareInventoryState map + maxHandlesCount + objServer 成员 + FirmwareInventory 接口注册/注销 + imageSize/characteristics/state/associatedHandle + mdrv2.cpp 传 objServer |

### libcper（1 个）
| 补丁 | 冲突原因 | rebase 处理 |
|---|---|---|
| 0001 Phytium CPER section | `Cper.c:221` 上下文变 | 手工重做：Cper.c GUID + Cper.h 结构体/宏 + cper-parse.h json-c include + 两个新文件（18+88 行）+ meson.build + cper-section.c 注册 |

### obmc-ikvm（1 个）
| 补丁 | 冲突原因 | rebase 处理 |
|---|---|---|
| 0001 Phytium virtual USB | `ikvm_input.cpp:49` 上下文变 | 手工重做：删除 connect() 的 UDC 发现块和 disconnect() 的清理块（61 行，与原补丁 63 行一致） |

## 四、未验证 → 已补验并落地（2 个）

之前 clone 超时，这次从 ourbmc 构建树的 git 对象库里取到上游提交（`git cat-file -t` 确认存在），检出后验证：

| 补丁 | 上游 SRCREV | 结果 |
|---|---|---|
| phosphor-ipmi-ipmb 0001 multiple ipmb devices | 0953bf99 | 冲突（上游 ctor 多了 retryTimer），手工 rebase 67 行 |
| nss-pam-ldapd 0001 pam set_ldap_env | 8ddb983a | **原样可打**，10 行 APPLIED |

---

## 五、最终统计

| 分类 | 数量 |
|---|---|
| 原样可打 | 8（7 + nss-pam-ldapd） |
| 上游已实现，删除 | 4（user-manager 0001 的 A/B/C 部分、0003、0004、pldm 0001） |
| rebase 后合入 | 18 |
| 未验证 | 0 |

导出的补丁：`/home/fky/patch-migration/rebased/`，共 22 个文件（dbus-sensors 6、entity-manager 3、phosphor-host-postd 3、smbios-mdr 3、其余各 1）。

## 六、遗留事项

1. **user-manager 0001 的 D 项（isLdapUser）**：上游没有这个参数。rebase 时 0005 已直接落在上游的 LDAP 分支（`user_mgr.cpp:1632`，`userPrivilege == "priv-admin"` 时加 `UserGroups={"hostconsole"}`），不再需要 isLdapUser 参数。**行为差异**：我们的 D 项是 `if (isUserExist(userName) && !isLdapUser)`，即"调用方标记为 LDAP 用户时，即使本地存在同名用户也走 LDAP 分支"；上游只有 `if (isUserExist(userName))`。如果现场有本地/LDAP 同名用户，上游会走本地分支——这一点要确认是否可接受。
2. **user-manager 0001 的 A 项**：上游 `createUser2` 是 map 式接口，调用方（bmcweb / webui）要跟着改。我们原来的 `CreateUser(..., passwordExpirationDays)` 签名和 yaml 里的 `PasswordExpirationDays` 参数要删掉。
3. **D-Bus 接口 yaml**：`meta-phytium-openbmc/.../phosphor-dbus-interfaces/yaml/xyz/openbmc_project/User/Manager.interface.yaml` 里我们加的 `CreateUser` 的 `PasswordExpirationDays` 参数，迁移后要删（上游已有 CreateUser2）。
4. **编译验证**：目前只做了源码级 rebase 和 `git apply` 验证，还没在新基线上跑 bitbake 编译。需要在新树里 `bitbake -p` 再 `bitbake obmc-phosphor-image` 验证。
