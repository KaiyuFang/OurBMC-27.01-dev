# OpenBMC 基线升级报告：ourbmc-2607 → master（分支 ourbmc-27.04）

- 日期：2026-12-17
- 分支：`~/openbmc` → `ourbmc-27.04`（HEAD `a974a20a`）
- 构建目录：`build/e2ps23-ourbmc`（MACHINE=e2ps23，DISTRO=ourbmc，`MACHINEOVERRIDES:append = ":tx16"`）
- 构建结果：**6312 个任务全部成功，0 ERROR**
- 构建日志：`~/logs/ourbmc-2704-e2ps23-tx16-20261217-1622.log`（第 95 行 `Tasks Summary: Attempted 6312 tasks ... all succeeded`）
- 产物：`./e2ps23-firmware-2704-tx16\`（static.mtd sha256 `338b807127046093d1572724116e1045206158837be0a9e33f35f347f69c85cb`）

**配套文件**

| 文件 | 用途 |
|---|---|
| `baseline-upgrade-report-20261217.xlsx` | 6 个 sheet：总览 / 改动清单（可筛选）/ 补丁映射 / 上游仓库 / 构建证据 / 复现命令 |
| `baseline-upgrade-report-20261217.docx` | 排版版报告，含 4 张图、源码超链接 |
| `report-charts/*.png` | 4 张图（置信度分布、类别分布、bmcweb 错误收敛、各仓库补丁数） |
| `baseline-upgrade-report-20261217.md` | 本文件 |

---

## 0. 一页结论

这次升级的改动分三层，按“别人会不会有意见”排。共 32 条。

| 级别 | 含义 | 条数 | 处理建议 |
|---|---|---|---|
| **A 零争议** | 上游规则强制或机械修复，不改就编不过；任何人在这个基线上都会做同样的事 | 20 | 可直接合入，不需要逐条讨论 |
| **B 需原作者点头** | 上游没有等价实现、必须保留我们的功能；但实现方式是我们选的 | 7 | 按仓库分给对应 owner 过目 |
| **C 有行为差异** | 两种做法都成立，或存在行为差异/未验证面，需要人拍板 | 5 | 需要你或产品确认 |

**最需要先看的 C 级三条**：

1. `user-manager` 的 PAM 加固补丁（旧 0003）被删了 —— 上游 `minlen` 默认 8 比我们的 6 更严，但**行为不同**，见 C-1。
2. `CreateUser` 的 `PasswordExpirationDays` 参数与上游 `CreateUser2` 并存 —— 接口冗余，见 C-2。
3. 只到构建成功，**没上板**，见 C-5。

---

## 1. 置信度分级标准

- **A**：有硬证据（编译器/QA 报错原文、上游源码删除、链接失败），且修法唯一。回退 = 恢复报错。
- **B**：上游没有等价实现，必须保留我们的功能；但实现方式是我们选的，需要 owner 确认“改得对”。
- **C**：两种做法都成立，或存在行为差异/未验证面，需要人拍板。

每条都给出：**改了什么 → 为什么 → 证据 → 源码链接 → 谁需要同意 → 怎么回退 → 改哪里**。

---

## 2. 改动总表（按置信度）

> 完整可筛选版本见 `baseline-upgrade-report-20261217.xlsx` 的「改动清单」sheet。

| ID | 级别 | 标题 | 类别 | 仓库 | 层内路径 | 迁移提交 |
|---|---|---|---|---|---|---|
| A-1 | A | fitImage 不再是合法 KERNEL_IMAGETYPE | master 新规则 | openbmc | `meta-phytium/conf/machine/include/phytium.inc` | — |
| A-2 | A | S = ${WORKDIR}/... 被 do_qa_unpack 拒绝（15 个 recipe） | master 新规则 | openbmc | `meta-phytium/recipes-core/udev/udev-mtd-partitions.bb 等 15 个 recipe` | — |
| A-3 | A | 30 个补丁补 Upstream-Status | master 新规则 | openbmc | `meta-phytium* 下 30 个 .patch` | — |
| A-4 | A | 4 个补丁按真实源码重生成（fuzz 被当致命错误） | master 新规则 | openbmc | `meta-phytium*/.../0001-*.patch 等 4 个` | — |
| A-5 | A | GCC 16 下关闭 CONFIG_GCC_PLUGINS | master 新规则 | linux-phytium | `meta-phytium/recipes-kernel/linux/linux-phytium/phytium-6.6.y/defconfig` | — |
| A-6 | A | openocd 的 destsuffix 改 ${BB_GIT_DEFAULT_DESTSUFFIX} | master 新规则 | openocd | `meta-phytium-openbmc/meta-common/recipes-devtools/openocd/openocd_%.bbappend` | — |
| A-7 | A | boost bbappend 去掉重复库 | 上游依赖升级 | boost | `meta-phytium-openbmc/meta-common/recipes-support/boost/boost_%.bbappend` | — |
| A-8 | A | u-boot host 编译加 -DOPENSSL_ENGINE_STUBS | 上游依赖升级 | u-boot-phytium-sdk | `meta-phytium/recipes-bsp/u-boot/u-boot-phytium.inc` | — |
| A-9 | A | phosphor-dbus-interfaces 补 meson 选项 | 上游依赖升级 | phosphor-dbus-interfaces | `meta-phytium-openbmc/meta-common/recipes-phosphor/dbus/phosphor-dbus-interfaces/meson.options\|meson.build` | — |
| A-10 | A | bmcweb 移除 fork 没有的 3 个 PACKAGECONFIG | 上游依赖升级 | bmcweb-fork | `meta-phytium-openbmc/meta-common/recipes-phosphor/interfaces/bmcweb_%.bbappend` | — |
| A-11 | A | phosphor-led-manager 改读 JSON | 上游依赖升级 | phosphor-led-manager | `meta-phytium-openbmc/meta-common/recipes-phosphor/leds/phosphor-led-manager/led-group-config.json` | — |
| A-12 | A | libcper 补回 base64.h 安装 | 上游依赖升级 | libcper | `meta-phytium-openbmc/meta-common/recipes-phosphor/libcper/libcper/0002-install-base64-header.patch` | — |
| A-13 | A | 恢复 FaultLogType / Dump.Entry.FaultLog 两个 YAML | 上游依赖升级 | phosphor-dbus-interfaces | `meta-phytium-openbmc/meta-common/recipes-phosphor/dbus/phosphor-dbus-interfaces/yaml/xyz/openbmc_project/Common/FaultLogType.interface.yaml` | — |
| A-14 | A | sdbusplus bus::match::match → sdbusplus::match | 上游依赖升级 | device-manager | `meta-phytium-openbmc/meta-common/recipes-phytium/device/device-manager/0001-sdbusplus-match-rename.patch` | — |
| A-15 | A | entity-manager 改用 std::flat_map + 补 <iostream> | 上游依赖升级 | entity-manager | `meta-phytium-openbmc/meta-common/recipes-phosphor/configuration/entity-manager/0001-rebase-0001-multi-binary-FRU.patch` | — |
| A-16 | A | virtual-media 用 boost process v1 头 | 上游依赖升级 | virtual-media | `meta-phytium-openbmc/meta-common/recipes-phosphor/virtual-media/virtual-media/0001-boost-1.92-process-v1-headers.patch` | — |
| A-17 | A | systemd 261：模板单元去掉 WantedBy= | 上游依赖升级 | gpio-manager | `meta-phytium/recipes-phytium/gpio/gpio-manager/0001-gpio-manager-drop-WantedBy-from-template.patch` | — |
| A-18 | A | user-manager 的 YAML 合并上游新增项 | 上游依赖升级 | phosphor-dbus-interfaces | `meta-phytium-openbmc/meta-common/recipes-phosphor/dbus/phosphor-dbus-interfaces/yaml/xyz/openbmc_project/User/Manager.interface.yaml` | — |
| A-19 | A | phosphor-software-manager 0003 摘除 | 上游依赖升级 | phosphor-software-manager | `meta-phytium-openbmc/meta-common/recipes-phosphor/flash/phosphor-software-manager/0003-*.patch（已删）` | — |
| A-20 | A | phytium-ras 的指针加法 bug | 上游依赖升级 | phosphor-dbus-interfaces | `meta-phytium-openbmc/meta-common/recipes-phytium/ras/phytium-ras/phytium-ras/phytium-ras-parse.cpp` | — |
| B-1 | B | 22 个补丁的 rebase 结果 | 补丁 rebase | 多仓库 | `meta-phytium*/.../000N-rebase-*.patch（见「补丁映射」表）` | 见「补丁映射」表 |
| B-2 | B | bmcweb 55 文件适配补丁 | 补丁 rebase | bmcweb-fork | `meta-phytium-openbmc/meta-common/recipes-phosphor/interfaces/bmcweb/0001-build-with-openssl4-sdbusplus-and-boost-1.92.patch` | — |
| B-3 | B | user-manager 保留 isLdapUser 参数 | 补丁 rebase | phosphor-user-manager | `meta-phytium-openbmc/meta-common/recipes-phosphor/user/phosphor-user-manager/0002-rebase-restore-isLdapUser-param-on-getUserInfo.patch` | 1e43dd7 |
| B-4 | B | user-manager 保留 PasswordExpirationDays | 补丁 rebase | phosphor-user-manager | `meta-phytium-openbmc/meta-common/recipes-phosphor/user/phosphor-user-manager/0003-rebase-restore-passwordExpirationDays-on-createUser.patch` | — |
| B-5 | B | nbdkit bbappend 去版本号 | 补丁 rebase | nbdkit | `meta-phytium-openbmc/meta-common/recipes-support/nbdkit/nbdkit_%.bbappend` | — |
| B-6 | B | wic 目录搬迁 | 层布局 | openbmc | `meta-phytium/files/wic/emmc-phytium.wks.in` | — |
| B-7 | B | openocd targets 目录 | 层布局 | openocd | `meta-phytium-openbmc/meta-common/recipes-devtools/openocd/openocd/targets/` | — |
| C-1 | C | user-manager PAM 加固补丁（旧 0003）被删除 | 行为差异 | phosphor-user-manager | `（旧层）meta-phytium-openbmc/.../phosphor-user-manager/0003-user-mgr-Harden-PAM-config-parsing-and-enforce-minle.patch` | — |
| C-2 | C | CreateUser 的 PasswordExpirationDays 与上游 CreateUser2 并存 | 行为差异 | phosphor-user-manager | `meta-phytium-openbmc/meta-common/recipes-phosphor/dbus/phosphor-dbus-interfaces/yaml/xyz/openbmc_project/User/Manager.interface.yaml` | — |
| C-3 | C | isLdapUser 的行为差异 | 行为差异 | phosphor-user-manager | `meta-phytium-openbmc/meta-common/recipes-phosphor/user/phosphor-user-manager/0002-rebase-restore-isLdapUser-param-on-getUserInfo.patch` | 1e43dd7 |
| C-4 | C | 三个层目录仍未提交 git | 交付状态 | openbmc | `meta-phytium/ meta-phytium-openbmc/ meta-phytium-test/` | — |
| C-5 | C | 未上板验证 | 交付状态 | openbmc | `./e2ps23-firmware-2704-tx16\` | — |

---

## 3. 逐条详情

### 3.1 A 级：零争议（20 条）

#### A-1 fitImage 不再是合法 KERNEL_IMAGETYPE

- **改了什么**：meta-phytium/conf/machine/include/phytium.inc: KERNEL_IMAGETYPE ?= "fitImage" → zImage / aarch64 Image + KERNEL_CLASSES ?= "kernel-fit-extra-artifacts"
- **为什么**：master 的 kernel.bbclass:97 直接 bb.error("fitImage is no longer supported...")，解析期失败
- **证据**：meta/classes-recipe/kernel.bbclass:97；meta-phytium-test/conf/machine/include/phytium.inc 同一修法已验证
- **源码链接**：[openbmc](https://github.com/openbmc/openbmc)（分支 `master`，基线 SRCREV `a974a20a`）
- **层内路径**：`meta-phytium/conf/machine/include/phytium.inc`
- **迁移提交**：无（非 rebase 项，见层内路径）
- **回退**：恢复该行即回到解析报错
- **谁需要同意**：无需（上游规则）

#### A-2 S = ${WORKDIR}/... 被 do_qa_unpack 拒绝（15 个 recipe）

- **改了什么**：8 个 git 类 recipe 删 S（默认 ${UNPACKDIR}/${BP}）；7 个改为 ${UNPACKDIR} 或 ${UNPACKDIR}/<dir>
- **为什么**：insane.bbclass:1450 对 S 含 ${WORKDIR} 直接 bb.fatal
- **证据**：meta/classes-global/insane.bbclass:1441-1452；bitbake -e 实测 git 解包到 ${UNPACKDIR}/${BP}
- **源码链接**：[openbmc](https://github.com/openbmc/openbmc)（分支 `master`，基线 SRCREV `a974a20a`）
- **层内路径**：`meta-phytium/recipes-core/udev/udev-mtd-partitions.bb 等 15 个 recipe`
- **迁移提交**：无（非 rebase 项，见层内路径）
- **回退**：恢复 S 即回到 fatal
- **谁需要同意**：无需（上游规则）

#### A-3 30 个补丁补 Upstream-Status

- **改了什么**：缺该字段的下游补丁加 Upstream-Status: Inappropriate [Phytium downstream]
- **为什么**：insane.bbclass:1283 的 patch-status QA 把缺失当致命错误
- **证据**：grep -rl 'Upstream-Status: Inappropriate \[Phytium downstream\]' 计数 30
- **源码链接**：[openbmc](https://github.com/openbmc/openbmc)（分支 `master`，基线 SRCREV `a974a20a`）
- **层内路径**：`meta-phytium* 下 30 个 .patch`
- **迁移提交**：无（非 rebase 项，见层内路径）
- **回退**：删该行即回到 QA 报错
- **谁需要同意**：无需（上游规则）

#### A-4 4 个补丁按真实源码重生成（fuzz 被当致命错误）

- **改了什么**：phosphor-ipmi-host 0001、phosphor-ipmi-ipmb 0001、phosphor-debug-collector 0001、phosphor-fan 0002
- **为什么**：master 的 patch-fuzz QA 把 fuzz 升级为 fatal；这 4 个补丁上下文与当前上游不一致
- **证据**：构建日志 QA Issue: Fuzz detected / Hunk #N FAILED；重生成后 do_patch 通过
- **源码链接**：[openbmc](https://github.com/openbmc/openbmc)（分支 `master`，基线 SRCREV `a974a20a`）
- **层内路径**：`meta-phytium*/.../0001-*.patch 等 4 个`
- **迁移提交**：无（非 rebase 项，见层内路径）
- **回退**：恢复旧补丁即回到 fuzz 报错
- **谁需要同意**：无需（上游规则）

#### A-5 GCC 16 下关闭 CONFIG_GCC_PLUGINS

- **改了什么**：meta-phytium/.../phytium-6.6.y/defconfig 关掉 GCC_PLUGINS / STRUCTLEAK / RANDSTRUCT 那组
- **为什么**：GCC 16 删了 CONST_CAST_TREE，randomize_layout_plugin 编不过
- **证据**：log.do_compile 报 'CONST_CAST_TREE' was not declared；meta-phytium-test 层同一修法已验证
- **源码链接**：[linux-phytium](https://gitee.com/ourbmc/linux)（分支 `dev-6.6`，基线 SRCREV `0f0d41c1589e453be87bbb0268e5a02a5e9a498b`）
- **层内路径**：`meta-phytium/recipes-kernel/linux/linux-phytium/phytium-6.6.y/defconfig`
- **迁移提交**：无（非 rebase 项，见层内路径）
- **回退**：恢复 defconfig 即回到编译失败
- **谁需要同意**：无需（上游规则）

#### A-6 openocd 的 destsuffix 改 ${BB_GIT_DEFAULT_DESTSUFFIX}

- **改了什么**：openocd_%.bbappend: destsuffix=git/jimtcl → destsuffix=${BB_GIT_DEFAULT_DESTSUFFIX}/jimtcl（libjaylink 同）
- **为什么**：oe-core 现在把 git 源码解到 ${UNPACKDIR}/${BP}，旧 git/ 布局找不到 jimtcl
- **证据**：configure: error: jimtcl not found；bitbake/lib/bb/fetch/git.py:666
- **源码链接**：[openocd](https://gitee.com/ourbmc/phyocd)（分支 `master`，基线 SRCREV `c8d6e1bfe725704a5e5ed6dca4ab57bd6622c3df`）
- **层内路径**：`meta-phytium-openbmc/meta-common/recipes-devtools/openocd/openocd_%.bbappend`
- **迁移提交**：无（非 rebase 项，见层内路径）
- **回退**：恢复即回到 configure 失败
- **谁需要同意**：无需（上游规则）

#### A-7 boost bbappend 去掉重复库

- **改了什么**：boost_%.bbappend 只保留 system（其余已在基础 BOOST_LIBS）
- **为什么**：重复导致 b2 收两次 --with-atomic，第二次 ln -sf 报 File exists
- **证据**：ln: failed to create symbolic link ... libboost_atomic-mt.a: File exists
- **源码链接**：[boost](https://github.com/boostorg/boost)（分支 `master`，基线 SRCREV ``）
- **层内路径**：`meta-phytium-openbmc/meta-common/recipes-support/boost/boost_%.bbappend`
- **迁移提交**：无（非 rebase 项，见层内路径）
- **回退**：恢复即回到 do_install 失败
- **谁需要同意**：无需（上游规则）

#### A-8 u-boot host 编译加 -DOPENSSL_ENGINE_STUBS

- **改了什么**：u-boot-phytium.inc 的 HOSTCC 追加该宏
- **为什么**：OpenSSL 4 删了 ENGINE API，u-boot 2022.01 的 rsa-sign.c 仍调用，链接失败
- **证据**：undefined reference to ENGINE_free 等；openssl/engine.h 提供 OPENSSL_ENGINE_STUBS 空实现
- **源码链接**：[u-boot-phytium-sdk](https://gitee.com/ourbmc/uboot)（分支 `v2022.01-Phytium-OurBMC`，基线 SRCREV `d2f0c4f1408b217b5b06e2c12f38986141070c5e`）
- **层内路径**：`meta-phytium/recipes-bsp/u-boot/u-boot-phytium.inc`
- **迁移提交**：无（非 rebase 项，见层内路径）
- **回退**：恢复即回到链接失败
- **谁需要同意**：无需（上游规则）

#### A-9 phosphor-dbus-interfaces 补 meson 选项

- **改了什么**：层内 meson.options / meson.build 补 data_com_ampere、data_com_qualcomm
- **为什么**：上游 recipe 的 do_write_config 按上游 options 生成 meson.cross，我们的 options 缺这两个 → Unknown option
- **证据**：ERROR: Unknown option: "data_com_qualcomm"
- **源码链接**：[phosphor-dbus-interfaces](https://github.com/openbmc/phosphor-dbus-interfaces)（分支 `master`，基线 SRCREV `7ff537f76de2bee983cf3dccdc7c5c5316a86cf3`）
- **层内路径**：`meta-phytium-openbmc/meta-common/recipes-phosphor/dbus/phosphor-dbus-interfaces/meson.options|meson.build`
- **迁移提交**：无（非 rebase 项，见层内路径）
- **回退**：恢复即回到 meson setup 失败
- **谁需要同意**：无需（上游规则）

#### A-10 bmcweb 移除 fork 没有的 3 个 PACKAGECONFIG

- **改了什么**：bmcweb_%.bbappend 加 PACKAGECONFIG:remove 并清空 PACKAGECONFIG[http-zstd] 等三个定义
- **为什么**：OurBMC fork 720f4e6d 的 meson.options 没有这三个选项，而 base.bbclass 对未启用项仍传 -D...=disabled
- **证据**：ERROR: Unknown option: "http-zstd"；清空定义后 bitbake -e 的 PACKAGECONFIG_CONFARGS 不再含它
- **源码链接**：[bmcweb-fork](https://gitee.com/ourbmc/bmcweb)（分支 `master`，基线 SRCREV `720f4e6db67ccfbf99defd5fd2312dd6d9d53e8f`）
- **层内路径**：`meta-phytium-openbmc/meta-common/recipes-phosphor/interfaces/bmcweb_%.bbappend`
- **迁移提交**：无（非 rebase 项，见层内路径）
- **回退**：恢复即回到 meson setup 失败
- **谁需要同意**：无需（上游规则）

#### A-11 phosphor-led-manager 改读 JSON

- **改了什么**：led.yaml 转成 led-group-config.json，bbappend 改为安装 JSON，删 use-yaml PACKAGECONFIG
- **为什么**：上游删了 use-yaml 和 YAML 解析，只读 /usr/share/phosphor-led-manager/led-group-config.json
- **证据**：ERROR: invalid PACKAGECONFIG(s): use-yaml；上游 manager/json-config.hpp 的 confFileName
- **源码链接**：[phosphor-led-manager](https://github.com/openbmc/phosphor-led-manager)（分支 `master`，基线 SRCREV `81650b39fd660d05910e30694b40a42dfd45ef0d`）
- **层内路径**：`meta-phytium-openbmc/meta-common/recipes-phosphor/leds/phosphor-led-manager/led-group-config.json`
- **迁移提交**：无（非 rebase 项，见层内路径）
- **回退**：恢复即回到 QA 报错
- **谁需要同意**：无需（上游规则）

#### A-12 libcper 补回 base64.h 安装

- **改了什么**：新增 0002-install-base64-header.patch
- **为什么**：上游 include/libcper/meson.build 的 install_headers 删了 base64.h，而 phytium-ras 仍 include <libcper/base64.h>
- **证据**：fatal error: libcper/base64.h: No such file or directory
- **源码链接**：[libcper](https://github.com/openbmc/libcper)（分支 `main`，基线 SRCREV `f4dd7000988e7b3d02cb2d1bb5c5e2dab3378c43`）
- **层内路径**：`meta-phytium-openbmc/meta-common/recipes-phosphor/libcper/libcper/0002-install-base64-header.patch`
- **迁移提交**：无（非 rebase 项，见层内路径）
- **回退**：恢复即回到编译失败
- **谁需要同意**：无需（上游规则）

#### A-13 恢复 FaultLogType / Dump.Entry.FaultLog 两个 YAML

- **改了什么**：从旧 SRCREV 9ca8d347 取回两个 YAML 放回层内 yaml/
- **为什么**：上游新 SRCREV 7ff537f7 删了它们，而 debug-collector 补丁仍 include Common/FaultLogType/server.hpp
- **证据**：fatal error: xyz/openbmc_project/Common/FaultLogType/server.hpp: No such file
- **源码链接**：[phosphor-dbus-interfaces](https://github.com/openbmc/phosphor-dbus-interfaces)（分支 `master`，基线 SRCREV `7ff537f76de2bee983cf3dccdc7c5c5316a86cf3`）
- **层内路径**：`meta-phytium-openbmc/meta-common/recipes-phosphor/dbus/phosphor-dbus-interfaces/yaml/xyz/openbmc_project/Common/FaultLogType.interface.yaml`
- **迁移提交**：无（非 rebase 项，见层内路径）
- **回退**：删两个 YAML 即回到编译失败
- **谁需要同意**：无需（上游规则）

#### A-14 sdbusplus bus::match::match → sdbusplus::match

- **改了什么**：device-manager 新增 0001-sdbusplus-match-rename.patch；phytium-ras 直接改层内源码（6 处）
- **为什么**：sdbusplus 改名（bus/match.hpp:197 using match_t = sdbusplus::match）
- **证据**：'match' is not a member of 'sdbusplus::bus::match'
- **源码链接**：[device-manager](https://gitee.com/tangyi2628/device-manager)（分支 `master`，基线 SRCREV `3b1a19305b6f898b61bdae41e848a0270ae44b16`）
- **层内路径**：`meta-phytium-openbmc/meta-common/recipes-phytium/device/device-manager/0001-sdbusplus-match-rename.patch`
- **迁移提交**：无（非 rebase 项，见层内路径）
- **回退**：恢复即回到编译失败
- **谁需要同意**：无需（上游规则）

#### A-15 entity-manager 改用 std::flat_map + 补 <iostream>

- **改了什么**：0001 补丁里 boost::container::flat_map → std::flat_map/DeviceMap，循环 auto& → auto&&；新增 0004 补 <iostream>
- **为什么**：上游 DeviceMap = std::flat_map<...>，boost 类型不再可转换；std::cerr 缺头
- **证据**：no matching function for call to construct_at(std::flat_map..., boost::container::flat_map&)
- **源码链接**：[entity-manager](https://github.com/openbmc/entity-manager)（分支 `master`，基线 SRCREV `3c0435d711934ba7507a0f0d1a61f22fb175aeee`）
- **层内路径**：`meta-phytium-openbmc/meta-common/recipes-phosphor/configuration/entity-manager/0001-rebase-0001-multi-binary-FRU.patch`
- **迁移提交**：无（非 rebase 项，见层内路径）
- **回退**：恢复即回到编译失败
- **谁需要同意**：无需（上游规则）

#### A-16 virtual-media 用 boost process v1 头

- **改了什么**：新增 0001-boost-1.92-process-v1-headers.patch（4 个文件改 boost/process/v1.hpp，meson 加 -DBOOST_PROCESS_VERSION=1）
- **为什么**：boost 1.92 把 process 拆成 v1/v2，顶层 async_pipe.hpp 不存在
- **证据**：fatal error: boost/process/async_pipe.hpp: No such file or directory
- **源码链接**：[virtual-media](https://gitee.com/openbmc_source/virtual-media)（分支 `master`，基线 SRCREV `aeff19745405020dd5204fd4ab61f6d96fec7519`）
- **层内路径**：`meta-phytium-openbmc/meta-common/recipes-phosphor/virtual-media/virtual-media/0001-boost-1.92-process-v1-headers.patch`
- **迁移提交**：无（非 rebase 项，见层内路径）
- **回退**：恢复即回到编译失败
- **谁需要同意**：无需（上游规则）

#### A-17 systemd 261：模板单元去掉 WantedBy=

- **改了什么**：gpio-manager 新增 0001-gpio-manager-drop-WantedBy-from-template.patch；host-postd 0002 里删 WantedBy=（hunk 计数 14→13）
- **为什么**：systemd 261 拒绝 systemctl enable <带 WantedBy 的模板>（EIDRM）
- **证据**：Refusing to operate on template unit gpio-manager@.service ...；install.c:2109
- **源码链接**：[gpio-manager](https://gitee.com/openbmc_source/gpio-manager)（分支 `master`，基线 SRCREV `18290f08d79998bdfaa086fcecf3bb5b3195af01`）
- **层内路径**：`meta-phytium/recipes-phytium/gpio/gpio-manager/0001-gpio-manager-drop-WantedBy-from-template.patch`
- **迁移提交**：无（非 rebase 项，见层内路径）
- **回退**：恢复即回到 do_rootfs 失败
- **谁需要同意**：无需（上游规则）

#### A-18 user-manager 的 YAML 合并上游新增项

- **改了什么**：层内 User/Manager.interface.yaml 合并上游的 CreateUser2、UserProperty、UserType，同时保留 IsLdapUser 和 PasswordExpirationDays
- **为什么**：不合并则 UserProperty/UserCreateMap 未声明，user-manager 编译失败
- **证据**：'UserProperty' ... does not name a type
- **源码链接**：[phosphor-dbus-interfaces](https://github.com/openbmc/phosphor-dbus-interfaces)（分支 `master`，基线 SRCREV `7ff537f76de2bee983cf3dccdc7c5c5316a86cf3`）
- **层内路径**：`meta-phytium-openbmc/meta-common/recipes-phosphor/dbus/phosphor-dbus-interfaces/yaml/xyz/openbmc_project/User/Manager.interface.yaml`
- **迁移提交**：无（非 rebase 项，见层内路径）
- **回退**：恢复旧 YAML 即回到编译失败
- **谁需要同意**：无需（上游规则）

#### A-19 phosphor-software-manager 0003 摘除

- **改了什么**：从 SRC_URI 移除并删除 0003-spawn-async-task-to-clean-used-BIOS-images.patch
- **为什么**：该 backport 内容已在上游（getIOContext 已删、ctx.spawn 已在、Activation(ctx,...) 已改），再打会 Hunk FAILED
- **证据**：Patch 0003 ... does not apply；上游源码逐项核对通过
- **源码链接**：[phosphor-software-manager](https://github.com/openbmc/phosphor-bmc-code-mgmt)（分支 `master`，基线 SRCREV ``）
- **层内路径**：`meta-phytium-openbmc/meta-common/recipes-phosphor/flash/phosphor-software-manager/0003-*.patch（已删）`
- **迁移提交**：无（非 rebase 项，见层内路径）
- **回退**：恢复即回到 do_patch 失败
- **谁需要同意**：无需（上游规则）

#### A-20 phytium-ras 的指针加法 bug

- **改了什么**：moduleCount += laneData[i] → *moduleCount += ...（两处）
- **为什么**：moduleCount 是 uint32_t*，原写法是指针算术，累计值从未写回；同时触发 -Werror=unused-but-set-parameter
- **证据**：编译报错 + 源码 phytium-ras-parse.cpp:585,630
- **源码链接**：[phosphor-dbus-interfaces](https://github.com/openbmc/phosphor-dbus-interfaces)（分支 `master`，基线 SRCREV `7ff537f76de2bee983cf3dccdc7c5c5316a86cf3`）
- **层内路径**：`meta-phytium-openbmc/meta-common/recipes-phytium/ras/phytium-ras/phytium-ras/phytium-ras-parse.cpp`
- **迁移提交**：无（非 rebase 项，见层内路径）
- **回退**：恢复即回到编译失败（且保留一个真 bug）
- **谁需要同意**：无需（上游规则）

### 3.2 B 级：需原作者点头（7 条）

#### B-1 22 个补丁的 rebase 结果

- **改了什么**：~/patch-migration/rebased/ 下 22 个补丁，已放入层内并接入 bbappend
- **为什么**：上游改动导致上下文变化，必须重做
- **证据**：patch-migration-result.md 逐条记录冲突原因与重做行数；rebased/ 22 个文件
- **源码链接**：多仓库
- **层内路径**：`meta-phytium*/.../000N-rebase-*.patch（见「补丁映射」表）`
- **迁移提交**：`见「补丁映射」表`（`~/patch-migration/trees/多仓库`）
- **回退**：git checkout 对应补丁文件
- **谁需要同意**：各仓库原作者

#### B-2 bmcweb 55 文件适配补丁

- **改了什么**：新增 0001-build-with-openssl4-sdbusplus-and-boost-1.92.patch（2318 行，55 文件）
- **为什么**：OurBMC fork 720f4e6d 落后上游 3220 提交，264 个编译错误（sdbusplus object_path 改名、OpenSSL 4 的 X509/ASN1、boost 1.92 formatter 冲突、beast field 改名）
- **证据**：git diff --stat 55 files；编译错误 264 → 100 → 9 → 4 → 0
- **源码链接**：[bmcweb-fork](https://gitee.com/ourbmc/bmcweb)（分支 `master`，基线 SRCREV `720f4e6db67ccfbf99defd5fd2312dd6d9d53e8f`）
- **层内路径**：`meta-phytium-openbmc/meta-common/recipes-phosphor/interfaces/bmcweb/0001-build-with-openssl4-sdbusplus-and-boost-1.92.patch`
- **迁移提交**：无（非 rebase 项，见层内路径）
- **回退**：删补丁 + 恢复 bbappend 的 SRC_URI
- **谁需要同意**：bmcweb fork 维护者（建议单独 review）

#### B-3 user-manager 保留 isLdapUser 参数

- **改了什么**：0002-rebase-restore-isLdapUser-param-on-getUserInfo.patch
- **为什么**：用户明确要求按「保留 isLdapUser 参数」补回
- **证据**：补丁内容 getUserInfo(std::string, bool isLdapUser) + isUserExist(userName) && !isLdapUser
- **源码链接**：[phosphor-user-manager](https://github.com/openbmc/phosphor-user-manager)（分支 `master`，基线 SRCREV `27ff229be5741d5157d0a4f345692930dc42cf74`）
- **层内路径**：`meta-phytium-openbmc/meta-common/recipes-phosphor/user/phosphor-user-manager/0002-rebase-restore-isLdapUser-param-on-getUserInfo.patch`
- **迁移提交**：`1e43dd7`（`~/patch-migration/trees/phosphor-user-manager`）
- **回退**：删补丁 + 从 bbappend 移除
- **谁需要同意**：user-manager 原作者（行为差异见 C-3）

#### B-4 user-manager 保留 PasswordExpirationDays

- **改了什么**：0003-rebase-restore-passwordExpirationDays-on-createUser.patch
- **为什么**：用户明确要求保留（这是我们自己加的参数，不是上游的）
- **证据**：补丁含 5 参数 createUser + chage -M 逻辑；YAML 里保留该参数
- **源码链接**：[phosphor-user-manager](https://github.com/openbmc/phosphor-user-manager)（分支 `master`，基线 SRCREV `27ff229be5741d5157d0a4f345692930dc42cf74`）
- **层内路径**：`meta-phytium-openbmc/meta-common/recipes-phosphor/user/phosphor-user-manager/0003-rebase-restore-passwordExpirationDays-on-createUser.patch`
- **迁移提交**：无（非 rebase 项，见层内路径）
- **回退**：删补丁 + 从 bbappend 移除
- **谁需要同意**：user-manager 原作者（与上游 CreateUser2 的关系见 C-2）

#### B-5 nbdkit bbappend 去版本号

- **改了什么**：nbdkit_1.40.4.bbappend → nbdkit_%.bbappend，xorriso 补丁保留
- **为什么**：用户明确要求
- **证据**：ls meta-phytium-openbmc/meta-common/recipes-support/nbdkit/
- **源码链接**：[nbdkit](https://github.com/libguestfs/nbdkit)（分支 `master`，基线 SRCREV ``）
- **层内路径**：`meta-phytium-openbmc/meta-common/recipes-support/nbdkit/nbdkit_%.bbappend`
- **迁移提交**：无（非 rebase 项，见层内路径）
- **回退**：改回带版本号文件名
- **谁需要同意**：nbdkit 补丁作者

#### B-6 wic 目录搬迁

- **改了什么**：meta-phytium/wic → meta-phytium/files/wic；meta-evb-pe2204/wic → files/wic
- **为什么**：上游层布局约定（files/ 下放非 recipe 文件）
- **证据**：diff -rq 显示旧层有 wic/，新层在 files/wic/
- **源码链接**：[openbmc](https://github.com/openbmc/openbmc)（分支 `master`，基线 SRCREV `a974a20a`）
- **层内路径**：`meta-phytium/files/wic/emmc-phytium.wks.in`
- **迁移提交**：无（非 rebase 项，见层内路径）
- **回退**：移回
- **谁需要同意**：层维护者

#### B-7 openocd targets 目录

- **改了什么**：openocd/target.cfg → openocd/targets/
- **为什么**：跟随上游 openocd recipe 的 do_install 期望（${UNPACKDIR}/targets/${MACHINE}.cfg）
- **证据**：openocd_%.bbappend 的 do_install 引用 targets/${MACHINE}.cfg
- **源码链接**：[openocd](https://gitee.com/ourbmc/phyocd)（分支 `master`，基线 SRCREV `c8d6e1bfe725704a5e5ed6dca4ab57bd6622c3df`）
- **层内路径**：`meta-phytium-openbmc/meta-common/recipes-devtools/openocd/openocd/targets/`
- **迁移提交**：无（非 rebase 项，见层内路径）
- **回退**：移回
- **谁需要同意**：层维护者

### 3.3 C 级：有行为差异，需要拍板（5 条）

#### C-1 user-manager PAM 加固补丁（旧 0003）被删除

- **改了什么**：旧层 0003-user-mgr-Harden-PAM-config-parsing-and-enforce-minle.patch 在新层没有，上游源码也没有 from_chars 校验和 pamMinPasswordLength
- **为什么**：删除依据（patch-migration-result.md）：上游 parseUnsignedConfigValue<T>() 做严格无符号解析，minPasswdLength = 8 比我们的 6 更严格
- **证据**：行为差异：minlen 我们 6 / 上游 8；setPamModuleConfValue 缺失属性时我们追加、上游不追加（if (found) 才 rename）
- **源码链接**：[phosphor-user-manager](https://github.com/openbmc/phosphor-user-manager)（分支 `master`，基线 SRCREV `27ff229be5741d5157d0a4f345692930dc42cf74`）
- **层内路径**：`（旧层）meta-phytium-openbmc/.../phosphor-user-manager/0003-user-mgr-Harden-PAM-config-parsing-and-enforce-minle.patch`
- **迁移提交**：无（非 rebase 项，见层内路径）
- **回退**：把旧 0003 重新 rebase 进新层
- **谁需要同意**：user-manager 原作者 + 用户

#### C-2 CreateUser 的 PasswordExpirationDays 与上游 CreateUser2 并存

- **改了什么**：上游把创建用户拆成 createUser(4 参数) + createUser2(UserCreateMap)；我们保留 5 参数 createUser（带 PasswordExpirationDays）
- **为什么**：D-Bus 接口上同时存在 CreateUser（5 参数）和 CreateUser2，调用方（bmcweb/webui）要明确用哪个
- **证据**：User/Manager.interface.yaml 里两者都在；user_mgr.hpp 两个 override 都在
- **源码链接**：[phosphor-user-manager](https://github.com/openbmc/phosphor-user-manager)（分支 `master`，基线 SRCREV `27ff229be5741d5157d0a4f345692930dc42cf74`）
- **层内路径**：`meta-phytium-openbmc/meta-common/recipes-phosphor/dbus/phosphor-dbus-interfaces/yaml/xyz/openbmc_project/User/Manager.interface.yaml`
- **迁移提交**：无（非 rebase 项，见层内路径）
- **回退**：删 0003 补丁 + 删 YAML 的 PasswordExpirationDays
- **谁需要同意**：用户 + bmcweb/webui 侧

#### C-3 isLdapUser 的行为差异

- **改了什么**：我们的 getUserInfo 是 if (isUserExist(userName) && !isLdapUser)；上游只有 if (isUserExist(userName))
- **为什么**：本地与 LDAP 存在同名用户时，我们走 LDAP 分支，上游走本地分支
- **证据**：patch-migration-result.md 第六节第 1 条已记录
- **源码链接**：[phosphor-user-manager](https://github.com/openbmc/phosphor-user-manager)（分支 `master`，基线 SRCREV `27ff229be5741d5157d0a4f345692930dc42cf74`）
- **层内路径**：`meta-phytium-openbmc/meta-common/recipes-phosphor/user/phosphor-user-manager/0002-rebase-restore-isLdapUser-param-on-getUserInfo.patch`
- **迁移提交**：`1e43dd7`（`~/patch-migration/trees/phosphor-user-manager`）
- **回退**：删 0002 补丁
- **谁需要同意**：用户确认现场是否存在同名用户

#### C-4 三个层目录仍未提交 git

- **改了什么**：git status 显示 ?? meta-phytium/、?? meta-phytium-openbmc/、?? meta-phytium-test/
- **为什么**：改动没有版本记录，别人无法 diff/review，也无法回退到本次改动前
- **证据**：git status --short 输出
- **源码链接**：[openbmc](https://github.com/openbmc/openbmc)（分支 `master`，基线 SRCREV `a974a20a`）
- **层内路径**：`meta-phytium/ meta-phytium-openbmc/ meta-phytium-test/`
- **迁移提交**：无（非 rebase 项，见层内路径）
- **回退**：不适用（待办）
- **谁需要同意**：用户决定是否提交

#### C-5 未上板验证

- **改了什么**：只做到构建成功（6312 任务、0 ERROR），没有烧录、没有启动日志
- **为什么**：构建成功 ≠ 能启动；历史上 test-6.6 就出现过能编出来但 panic
- **证据**：本次没有板端日志
- **源码链接**：[openbmc](https://github.com/openbmc/openbmc)（分支 `master`，基线 SRCREV `a974a20a`）
- **层内路径**：`./e2ps23-firmware-2704-tx16\`
- **迁移提交**：无（非 rebase 项，见层内路径）
- **回退**：不适用
- **谁需要同意**：用户安排上板

---

## 4. 补丁映射：层内补丁 → 上游仓库 → 迁移提交

> 这是“别人怎么二次修改”的入口：拿到层内补丁名，查这张表就知道上游仓库、基线 SRCREV、迁移提交 SHA、rebased 文件。

| 上游仓库 | 仓库 URL | 基线 SRCREV | 层内补丁 | rebased 文件 | 迁移提交 SHA | 提交说明 |
|---|---|---|---|---|---|---|
| dbus-sensors | [https://github.com/openbmc/dbus-sensors](https://github.com/openbmc/dbus-sensors) | `ce706f06` | `0001-applied-0001-0003-0005-apply-ok.patch` | `dbus-sensors-01/03/05.patch` | `9c1267f` | applied: 0001 0003 0005 (apply-ok) |
| dbus-sensors | [https://github.com/openbmc/dbus-sensors](https://github.com/openbmc/dbus-sensors) | `ce706f06` | `0002-rebase-0002-FanMain-Phytium-fan.patch` | `dbus-sensors-02.patch` | `6954b04` | rebase: 0002 FanMain Phytium fan |
| dbus-sensors | [https://github.com/openbmc/dbus-sensors](https://github.com/openbmc/dbus-sensors) | `ce706f06` | `0003-rebase-0004-HwmonTemp-SCMI.patch` | `dbus-sensors-04.patch` | `e0b7683` | rebase: 0004 HwmonTemp SCMI |
| dbus-sensors | [https://github.com/openbmc/dbus-sensors](https://github.com/openbmc/dbus-sensors) | `ce706f06` | `0004-rebase-0006-IpmbSensor-CommandData.patch` | `dbus-sensors-06.patch` | `b9ff051` | rebase: 0006 IpmbSensor CommandData |
| dbus-sensors | [https://github.com/openbmc/dbus-sensors](https://github.com/openbmc/dbus-sensors) | `ce706f06` | `0005-rebase-0007-mctp-power-state-binding.patch` | `dbus-sensors-07.patch` | `ee9d44a` | rebase: 0007 mctp power state binding |
| dbus-sensors | [https://github.com/openbmc/dbus-sensors](https://github.com/openbmc/dbus-sensors) | `ce706f06` | `0006-rebase-0008-intrusion-match-lifetime.patch` | `dbus-sensors-08.patch` | `171701e` | rebase: 0008 intrusion match lifetime |
| entity-manager | [https://github.com/openbmc/entity-manager](https://github.com/openbmc/entity-manager) | `3c0435d7` | `0001-rebase-0001-multi-binary-FRU.patch` | `entity-manager-01.patch` | `998d55c` | rebase: 0001 multi binary FRU |
| entity-manager | [https://github.com/openbmc/entity-manager](https://github.com/openbmc/entity-manager) | `3c0435d7` | `0002-rebase-0002-cooling-cooled-by-associations.patch` | `entity-manager-02.patch` | `1edc957` | rebase: 0002 cooling/cooled_by associations |
| entity-manager | [https://github.com/openbmc/entity-manager](https://github.com/openbmc/entity-manager) | `3c0435d7` | `0003-rebase-0003-I2C-mux-bus-mapping.patch` | `entity-manager-03.patch` | `171c146` | rebase: 0003 I2C mux bus mapping |
| entity-manager | [https://github.com/openbmc/entity-manager](https://github.com/openbmc/entity-manager) | `3c0435d7` | `0004-add-missing-includes-for-fru_device.patch` | `（新增，非 rebase）` | `—` | — |
| phosphor-host-postd | [https://github.com/openbmc/phosphor-host-postd](https://github.com/openbmc/phosphor-host-postd) | `d3a3fb88` | `0001-applied-0001-snoopd-two-port-mode.patch` | `phosphor-host-postd-01.patch` | `66cbbbe` | applied: 0001 snoopd two-port mode |
| phosphor-host-postd | [https://github.com/openbmc/phosphor-host-postd](https://github.com/openbmc/phosphor-host-postd) | `d3a3fb88` | `0002-rebase-0002-boot-monitor.patch` | `phosphor-host-postd-02.patch` | `1c4576c` | rebase: 0002 boot-monitor |
| phosphor-host-postd | [https://github.com/openbmc/phosphor-host-postd](https://github.com/openbmc/phosphor-host-postd) | `d3a3fb88` | `0003-rebase-0003-boot-monitor-microseconds.patch` | `phosphor-host-postd-03.patch` | `c108fe1` | rebase: 0003 boot-monitor microseconds |
| phosphor-ipmi-net | [https://github.com/openbmc/phosphor-net-ipmid](https://github.com/openbmc/phosphor-net-ipmid) | `d0e5dc4` | `0001-applied-0001-ipmi-audit-record.patch` | `phosphor-ipmi-net-01.patch` | `7499cef` | applied: 0001 ipmi audit record |
| phosphor-ipmi-ipmb | [https://github.com/openbmc/ipmbbridge](https://github.com/openbmc/ipmbbridge) | `0953bf99` | `0001-rebase-0001-multiple-ipmb-devices-on-same-bus.patch` | `phosphor-ipmi-ipmb-01.patch` | `680426a` | rebase: 0001 multiple ipmb devices on same bus |
| phosphor-state-manager | [https://github.com/openbmc/phosphor-state-manager](https://github.com/openbmc/phosphor-state-manager) | `f10b56e` | `0001-rebase-0001-chassis-target-service-0002-LastStateOn-flag.patch` | `phosphor-state-manager-01.patch` | `2629f5b` | rebase: 0001 chassis target service + 0002 LastStateOn flag |
| phosphor-user-manager | [https://github.com/openbmc/phosphor-user-manager](https://github.com/openbmc/phosphor-user-manager) | `27ff229b` | `0001-rebase-0002-userFailedAttempts-0005-hostconsole.patch` | `phosphor-user-manager-01.patch` | `e826000` | rebase: 0002 userFailedAttempts + 0005 hostconsole |
| phosphor-user-manager | [https://github.com/openbmc/phosphor-user-manager](https://github.com/openbmc/phosphor-user-manager) | `27ff229b` | `0002-rebase-restore-isLdapUser-param-on-getUserInfo.patch` | `phosphor-user-manager-02.patch` | `1e43dd7` | rebase: restore isLdapUser param on getUserInfo |
| phosphor-user-manager | [https://github.com/openbmc/phosphor-user-manager](https://github.com/openbmc/phosphor-user-manager) | `27ff229b` | `0003-rebase-restore-passwordExpirationDays-on-createUser.patch` | `（新增，非 rebase）` | `—` | — |
| smbios-mdr | [https://github.com/openbmc/smbios-mdr](https://github.com/openbmc/smbios-mdr) | `d8e6f47f` | `0001-applied-0001-buildDate-0004-mdrv2-entry-point.patch` | `smbios-mdr-01.patch` | `a0d2db3` | applied: 0001 buildDate + 0004 mdrv2 entry point |
| smbios-mdr | [https://github.com/openbmc/smbios-mdr](https://github.com/openbmc/smbios-mdr) | `d8e6f47f` | `0002-rebase-0002-cache-tables.patch` | `smbios-mdr-02.patch` | `8d80518` | rebase: 0002 cache tables |
| smbios-mdr | [https://github.com/openbmc/smbios-mdr](https://github.com/openbmc/smbios-mdr) | `d8e6f47f` | `0003-rebase-0003-firmware-inventory-type-45.patch` | `smbios-mdr-03.patch` | `92c7792` | rebase: 0003 firmware_inventory type 45 |
| libcper | [https://github.com/openbmc/libcper](https://github.com/openbmc/libcper) | `f4dd7000` | `0001-rebase-0001-Phytium-CPER-section.patch` | `libcper-01.patch` | `a7cd827` | rebase: 0001 Phytium CPER section |
| libcper | [https://github.com/openbmc/libcper](https://github.com/openbmc/libcper) | `f4dd7000` | `0002-install-base64-header.patch` | `（新增，非 rebase）` | `—` | — |
| obmc-ikvm | [https://github.com/openbmc/obmc-ikvm](https://github.com/openbmc/obmc-ikvm) | `a4ba6fbc` | `0001-rebase-0001-Phytium-virtual-USB.patch` | `obmc-ikvm-01.patch` | `dfd3f6d` | rebase: 0001 Phytium virtual USB |
| nss-pam-ldapd | [https://github.com/arthurdejong/nss-pam-ldapd](https://github.com/arthurdejong/nss-pam-ldapd) | `8ddb983a` | `0001-applied-0001-pam-set-ldap-env.patch` | `nss-pam-ldapd-01.patch` | `48d444b` | applied: 0001 pam set_ldap_env |
| bmcweb-fork | [https://gitee.com/ourbmc/bmcweb](https://gitee.com/ourbmc/bmcweb) | `db9f4e38` | `0001-build-with-openssl4-sdbusplus-and-boost-1.92.patch` | `（新增，非 rebase）` | `—` | — |
| virtual-media | [https://gitee.com/openbmc_source/virtual-media](https://gitee.com/openbmc_source/virtual-media) | `aeff1974` | `0001-boost-1.92-process-v1-headers.patch` | `（新增，非 rebase）` | `—` | — |
| device-manager | [https://gitee.com/tangyi2628/device-manager](https://gitee.com/tangyi2628/device-manager) | `3b1a1930` | `0001-sdbusplus-match-rename.patch` | `（新增，非 rebase）` | `—` | — |
| gpio-manager | [https://gitee.com/openbmc_source/gpio-manager](https://gitee.com/openbmc_source/gpio-manager) | `18290f08` | `0001-gpio-manager-drop-WantedBy-from-template.patch` | `（新增，非 rebase）` | `—` | — |

**迁移提交所在目录**：`~/patch-migration/trees/<repo>/`（每个仓库一个 git 树，`git log --oneline` 可看到上表的 commit）。

**rebased 补丁目录**：`~/patch-migration/rebased/`（22 个文件）。

---

## 5. 上游仓库与源码链接

| 仓库 | URL | 分支 | 本次基线 SRCREV | 迁移提交数 |
|---|---|---|---|---|
| openbmc | [https://github.com/openbmc/openbmc](https://github.com/openbmc/openbmc) | `master` | `a974a20a` | 0 |
| dbus-sensors | [https://github.com/openbmc/dbus-sensors](https://github.com/openbmc/dbus-sensors) | `master` | `ce706f061f2b6877e953fa0ad8f5200e99f15854` | 6 |
| entity-manager | [https://github.com/openbmc/entity-manager](https://github.com/openbmc/entity-manager) | `master` | `3c0435d711934ba7507a0f0d1a61f22fb175aeee` | 3 |
| libcper | [https://github.com/openbmc/libcper](https://github.com/openbmc/libcper) | `main` | `f4dd7000988e7b3d02cb2d1bb5c5e2dab3378c43` | 1 |
| nss-pam-ldapd | [https://github.com/arthurdejong/nss-pam-ldapd](https://github.com/arthurdejong/nss-pam-ldapd) | `master` | `8ddb983a546f632986a84a784c4625110f7782a2` | 1 |
| obmc-ikvm | [https://github.com/openbmc/obmc-ikvm](https://github.com/openbmc/obmc-ikvm) | `master` | `a4ba6fbcae6b7b911994deee864232169e6ff2d9` | 1 |
| phosphor-host-postd | [https://github.com/openbmc/phosphor-host-postd](https://github.com/openbmc/phosphor-host-postd) | `master` | `d3a3fb88b233f8babf8c04270771f6754f124ab2` | 3 |
| phosphor-ipmi-ipmb | [https://github.com/openbmc/ipmbbridge](https://github.com/openbmc/ipmbbridge) | `master` | `0953bf99fae05d9fcb4de8d23a4444bb8c743793` | 1 |
| phosphor-ipmi-net | [https://github.com/openbmc/phosphor-net-ipmid](https://github.com/openbmc/phosphor-net-ipmid) | `master` | `1d6c85f05a33ca91e8efabdb53b47fbb27b0eb27` | 1 |
| phosphor-state-manager | [https://github.com/openbmc/phosphor-state-manager](https://github.com/openbmc/phosphor-state-manager) | `master` | `f10b56e` | 1 |
| phosphor-user-manager | [https://github.com/openbmc/phosphor-user-manager](https://github.com/openbmc/phosphor-user-manager) | `master` | `27ff229be5741d5157d0a4f345692930dc42cf74` | 2 |
| smbios-mdr | [https://github.com/openbmc/smbios-mdr](https://github.com/openbmc/smbios-mdr) | `master` | `d8e6f47fe645d8c6f4781b89f7c7f19945566d9c` | 3 |
| pldm | [https://github.com/openbmc/pldm](https://github.com/openbmc/pldm) | `master` | `dfb79e8` | 0 |
| bmcweb | [https://github.com/openbmc/bmcweb](https://github.com/openbmc/bmcweb) | `master` | `db9f4e381bfa672229e9e08a26bf1bc2a2c038da` | 0 |
| bmcweb-fork | [https://gitee.com/ourbmc/bmcweb](https://gitee.com/ourbmc/bmcweb) | `master` | `720f4e6db67ccfbf99defd5fd2312dd6d9d53e8f` | 0 |
| virtual-media | [https://gitee.com/openbmc_source/virtual-media](https://gitee.com/openbmc_source/virtual-media) | `master` | `aeff19745405020dd5204fd4ab61f6d96fec7519` | 0 |
| gpio-manager | [https://gitee.com/openbmc_source/gpio-manager](https://gitee.com/openbmc_source/gpio-manager) | `master` | `18290f08d79998bdfaa086fcecf3bb5b3195af01` | 0 |
| device-manager | [https://gitee.com/tangyi2628/device-manager](https://gitee.com/tangyi2628/device-manager) | `master` | `3b1a19305b6f898b61bdae41e848a0270ae44b16` | 0 |
| loadsvf | [https://github.com/Nuvoton-Israel/loadsvf](https://github.com/Nuvoton-Israel/loadsvf) | `master` | `535bfe23c3372fce6cfd40df42d1dc281f826c75` | 0 |
| power-manager | [https://gitee.com/openbmc_source/power-limit](https://gitee.com/openbmc_source/power-limit) | `master` | `f7925fdb7adb9ac8ffe1b14022c3923fd8cd082b` | 0 |
| phosphor-dbus-interfaces | [https://github.com/openbmc/phosphor-dbus-interfaces](https://github.com/openbmc/phosphor-dbus-interfaces) | `master` | `7ff537f76de2bee983cf3dccdc7c5c5316a86cf3` | 0 |
| linux-phytium | [https://gitee.com/ourbmc/linux](https://gitee.com/ourbmc/linux) | `dev-6.6` | `0f0d41c1589e453be87bbb0268e5a02a5e9a498b` | 0 |
| u-boot-phytium-sdk | [https://gitee.com/ourbmc/uboot](https://gitee.com/ourbmc/uboot) | `v2022.01-Phytium-OurBMC` | `d2f0c4f1408b217b5b06e2c12f38986141070c5e` | 0 |
| phosphor-led-manager | [https://github.com/openbmc/phosphor-led-manager](https://github.com/openbmc/phosphor-led-manager) | `master` | `81650b39fd660d05910e30694b40a42dfd45ef0d` | 0 |
| openocd | [https://gitee.com/ourbmc/phyocd](https://gitee.com/ourbmc/phyocd) | `master` | `c8d6e1bfe725704a5e5ed6dca4ab57bd6622c3df` | 0 |
| phosphor-software-manager | [https://github.com/openbmc/phosphor-bmc-code-mgmt](https://github.com/openbmc/phosphor-bmc-code-mgmt) | `master` | `` | 0 |
| boost | [https://github.com/boostorg/boost](https://github.com/boostorg/boost) | `master` | `` | 0 |
| nbdkit | [https://github.com/libguestfs/nbdkit](https://github.com/libguestfs/nbdkit) | `master` | `` | 0 |

**openbmc 主仓**：`https://github.com/openbmc/openbmc`（本地 `~/openbmc`，分支 `ourbmc-27.04`，HEAD `a974a20a`）。

---

## 6. 证据索引（可复现）

| 证据 | 位置 |
|---|---|
| 构建日志 | `~/logs/ourbmc-2704-e2ps23-tx16-20261217-1622.log` |
| 构建结果 | 该日志第 95 行 `Tasks Summary: Attempted 6312 tasks ... all succeeded`；`grep -c '^ERROR'` = 0 |
| 产物 | `./e2ps23-firmware-2704-tx16\`（static.mtd / fitImage / u-boot / manifest / SHA256SUMS） |
| 迁移决策记录 | `./patch-migration-result.md`（22 个 rebase、4 个删除的逐条依据） |
| 迁移矩阵 | `./patch-migration-matrix.md` |
| 改动清单 | `./e2ps23-firmware-2704-tx16\移植改动清单.md` |
| 旧层基线 | `~/ourbmc-2607/`（对比用） |
| 新层 | `~/openbmc/meta-phytium*` |
| rebase 树 | `~/patch-migration/trees/`、`~/patch-migration/rebased/` |

复现命令：

```bash
# 构建结果
tail -3 ~/logs/ourbmc-2704-e2ps23-tx16-20261217-1622.log
grep -c '^ERROR' ~/logs/ourbmc-2704-e2ps23-tx16-20261217-1622.log

# 层差异
diff -rq ~/ourbmc-2607/meta-phytium ~/openbmc/meta-phytium
diff -rq ~/ourbmc-2607/meta-phytium-openbmc ~/openbmc/meta-phytium-openbmc

# 产物校验
sha256sum -c ./e2ps23-firmware-2704-tx16/SHA256SUMS.txt

# 迁移提交（每个仓库的 rebase 提交）
for d in ~/patch-migration/trees/*/; do echo "--- $(basename $d)"; git -C "$d" log --oneline -8; done

# rebased 补丁
ls -1 ~/patch-migration/rebased/
```

---

## 7. 回退方法

- **单个补丁**：`git checkout` 对应补丁文件 + 从 bbappend 的 SRC_URI 移除该行。
- **单个 recipe 配置**：恢复 `ourbmc-2607` 对应文件（`cp ~/ourbmc-2607/<path> ~/openbmc/<path>`）。
- **整层回退**：`meta-phytium*` 三个目录是 untracked，没有 git 历史；回退只能从 `ourbmc-2607` 整层覆盖。
- **构建回退**：`build/e2ps23-ourbmc` 的 `tmp/` 可清，sstate 在 `~/openbmc-sstate`。

---

## 8. 未完成项（按优先级）

1. **上板验证**（C-5）—— 烧 static.mtd，抓启动日志，确认能到 login。
2. **提交 git**（C-4）—— 三个层目录 untracked，建议提交到 `ourbmc-27.04` 或单独分支。
3. **C-1/C-2/C-3 拍板** —— PAM 加固是否恢复、CreateUser 双接口是否收敛、isLdapUser 是否保留。
4. **bmcweb 补丁 review**（B-2）—— 55 文件，建议 fork 维护者单独过一遍。
5. **22 个 rebase 补丁 review**（B-1）—— 按仓库分给原作者。

---

*报告生成：2026-12-17。所有结论均来自本次构建日志、层文件对比与 `patch-migration-result.md`；未标注来源的数字均为实测。*
