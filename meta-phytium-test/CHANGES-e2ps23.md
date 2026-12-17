# e2ps23 固件能编出来所做的「最小改动」清单

> 结论先行：**7 个文件**（3 个新增 + 4 个修改），全部集中在 `~/openbmc/meta-phytium-test/` 这一个层里，
> 没有改动任何上游层（meta-phosphor / oe-core / meta-aspeed 一行未动），因此 `git pull` 升级 master 不会冲突。

---

## 一、总览

| # | 文件（相对 `meta-phytium-test/`） | 类型 | 一句话改动 |
|---|---|---|---|
| 1 | `conf/machine/e2ps23.conf` | 新增 | 新机型定义（含板型变体开关） |
| 2 | `recipes-kernel/linux/linux-phytium/phytium-bmc-e2ps23.dts` | 新增 | e2ps23 设备树（社区 meta-tx 的 tx16 版） |
| 3 | `recipes-bsp/u-boot/files/pbf-e2ps23.bin` | 新增 | e2ps23 专用 PBF 引导固件（社区 meta-tx 版） |
| 4 | `recipes-kernel/linux/linux-phytium/defconfig` | 修改 | 4 组内核配置对齐（见第三节） |
| 5 | `recipes-bsp/u-boot/u-boot-fw-utils-phytium-sdk_2022.01.bb` | 修改 | `PROVIDES` 去冲突 + 补 `FILES` |
| 6 | `recipes-kernel/linux/linux-phytium_6.6.bb` | 修改 | DTS 文件名由写死改为按 `${MACHINE}` |
| 7 | `conf/machine/phytium-e2000.conf` | 修改 | 补 `FEATURE_PACKAGES_obmc-system-mgmt = ""` |

---

## 二、三个新增文件

### 1. `conf/machine/e2ps23.conf`

从社区 `meta-phytium-openbmc/meta-tx/conf/machine/e2ps23.conf` 移植，去掉 PLDM（首次上电不需要），
补上本层的两条约定：

```bitbake
KERNEL_DEVICETREE = "phytium/phytium-bmc-e2ps23.dtb"

PHYTIUM_BOARD_VARIANT ?= "tx16"          # 板型变体：tx16 / tx32 / tx64
MACHINEOVERRIDES .= ":${PHYTIUM_BOARD_VARIANT}"

FEATURE_PACKAGES_obmc-system-mgmt = ""    # 上游无默认 provider，先清空（见第四节）
```

### 2. `phytium-bmc-e2ps23.dts`

来源：`meta-tx/recipes-kernel/linux/linux-phytium/phytium-6.6.y/tx16/phytium-bmc-e2ps23.dts`（362 行）。
它 `#include` 本层已有的 `pe2201-bmc.dtsi` 和 `openbmc-pe2201-flash-layout.dtsi`。

### 3. `pbf-e2ps23.bin`

来源：`meta-tx/recipes-bsp/u-boot/u-boot-phytium-sdk/pbf.bin`，1536 KiB。

**这是最关键的一个"新增"**：PBF（Phytium Boot Firmware，含 SoC ROM 初始化 + DDR 训练 + ATF）**随板卡 DDR 配置而异**。
社区 meta-tx 的 PBF（md5 `0fa1c12c…`）与我们原有的 e2tss 版（md5 `2d29456a…`）**校验和不同**，不能混用。

---

## 三、内核 defconfig 的 4 组改动（唯一的"非机械"改动）

`diff -u <社区原版> <本层>` 只差这 12 行：

```diff
@@ Boot options @@
-# CONFIG_EFI is not set
+CONFIG_EFI=y
+CONFIG_ACPI=y

@@ CPU Frequency scaling @@
-# CONFIG_CPU_FREQ is not set
+CONFIG_CPU_FREQ=y
+CONFIG_CPU_FREQ_GOV_PERFORMANCE=y
+CONFIG_CPU_FREQ_GOV_ONDEMAND=y
+CONFIG_CPU_FREQ_DEFAULT_GOV_ONDEMAND=y

@@ Kernel hardening options @@
-CONFIG_GCC_PLUGINS=y
+# CONFIG_GCC_PLUGINS is not set
-CONFIG_GCC_PLUGIN_STRUCTLEAK=y
+# CONFIG_GCC_PLUGIN_STRUCTLEAK is not set
-CONFIG_GCC_PLUGIN_STRUCTLEAK_BYREF_ALL=y
+# CONFIG_GCC_PLUGIN_STRUCTLEAK_BYREF_ALL is not set
-CONFIG_RANDSTRUCT_FULL=y
+# CONFIG_RANDSTRUCT_FULL is not set
-CONFIG_RANDSTRUCT=y
+# CONFIG_RANDSTRUCT is not set
-CONFIG_GCC_PLUGIN_RANDSTRUCT=y
+# CONFIG_GCC_PLUGIN_RANDSTRUCT is not set
```

**为什么改这 4 组**（都是"配置与内核树的假设不一致"，不是随意加功能）：

| 组 | 症状 | 根因 |
|---|---|---|
| **GCC 插件** | `randomize_layout_plugin.so` 编译失败：`'CONST_CAST_TREE' was not declared` | kernel 6.6 的 GCC 插件用了新版 GCC（16.1.0）已删除的内部 API。这些是安全加固特性，对首次上电无影响。 |
| **EFI** | `smp.c:756: 'cpu_madt_gicc' undeclared` | Phytium 树把 `select ARCH_SUPPORTS_ACPI` 从上游的 `config ARM64` **挪进了 EFI 块**（arm64/Kconfig:2272）。EFI 关着 → `ARCH_SUPPORTS_ACPI` 未选 → **`CONFIG_ACPI` 在配置里完全不可见**（连 `# CONFIG_ACPI is not set` 都没有）→ `smp.c` 里被 `#ifdef CONFIG_ACPI` 包住的声明被编译掉，而 756 行的使用处**没有守卫**。 |
| **ACPI** | 同上 | 该树的 ACPI 有效默认值是 `n`，即使 `ARCH_SUPPORTS_ACPI=y` 也必须显式打开。 |
| **CPU_FREQ** | `thermal_core.c:469: 'cpufreq_boost_supported' implicit declaration` | `include/linux/cpufreq.h` 的 `!CONFIG_CPU_FREQ` 分支**缺少 `cpufreq_boost_supported()` 内联桩**（上游 mainline 有），而 `thermal_core.c` 无条件调用它。 |

> 换句话说：**Phytium 的 defconfig 和它自己的内核树是脱节的**——树里多处代码假定 ACPI / CPU_FREQ 已开，
> 而 defconfig 把它们关了。我们的处理是"让配置去对齐树的假设"（改 defconfig），而不是去给源码打补丁。
> 原文件已备份为 `defconfig.orig`。

---

## 四、三个修改文件

### 5. `u-boot-fw-utils-phytium-sdk_2022.01.bb`

```diff
-PROVIDES += "u-boot-fw-utils"          # 继承自 u-boot.inc 的 PROVIDES = "virtual/bootloader" 没被覆盖
+PROVIDES = "u-boot-fw-utils"           # 改成赋值，去掉 virtual/bootloader，避免与真 u-boot 配方冲突被跳过

+# u-boot.inc 覆盖了 FILES:${PN}，导致 fw_printenv/fw_setenv 不属于任何包 → QA 报
+# "installed but not shipped"
+FILES:${PN} = "${base_sbindir}/fw_printenv ${base_sbindir}/fw_setenv ${sysconfdir}/fw_env.config"
```

### 6. `linux-phytium_6.6.bb`

```diff
-    file://phytium-bmc-e2000.dts \
+    file://phytium-bmc-${MACHINE}.dts \

 do_patch:append() {
-	      ${UNPACKDIR}/phytium-bmc-e2000.dts \
+	      ${UNPACKDIR}/phytium-bmc-${MACHINE}.dts \
-	grep -q 'phytium-bmc-e2000.dtb' ${dtsdir}/Makefile || \
-	    echo 'dtb-$(CONFIG_ARCH_PHYTIUM) += phytium-bmc-e2000.dtb' >> ${dtsdir}/Makefile
+	grep -q 'phytium-bmc-${MACHINE}.dtb' ${dtsdir}/Makefile || \
+	    echo 'dtb-$(CONFIG_ARCH_PHYTIUM) += phytium-bmc-${MACHINE}.dtb' >> ${dtsdir}/Makefile
 }
```

一个配方同时服务 `phytium-e2000` 和 `e2ps23` 两个机型。

### 7. `phytium-e2000.conf`（尾部追加）

```bitbake
FEATURE_PACKAGES_obmc-system-mgmt = ""
```

**原因**：上游 `obmc-phosphor-image.bbclass:60` 把该 feature 映射成 `virtual-obmc-system-mgmt`，
但**上游没有任何默认 provider**（各机型须自带 package group）。上游 evb 机型是靠
`obmc-evb-common.inc` 的 `MACHINEOVERRIDES .= "phosphor-evb:"` 让这个 feature 变空来规避的。
本层沿用同一思路；产品化时应改为携带 `packagegroup-phytium-apps` 并提供该 virtual（留了 TODO）。

---

## 五、层外的东西（不是源码改动，但缺了编不出来）

| 位置 | 内容 | 说明 |
|---|---|---|
| `~/openbmc-downloads/git2/github.com.openbmc.kcsbridge.git` | kcsbridge 裸库缓存 | `phosphor-ipmi-kcs` 依赖；GitHub 限流时靠 `~/bin/kcsbridge-fetch.sh` 重试拉取 |
| `build/e2ps23/conf/local.conf` | 并行度 / DL_DIR / SSTATE_DIR | 由 `~/bin/build-fg.sh` 每次构建自动写入，非手工维护 |

---

## 六、如何查看这些改动

### 进入目录

```powershell
wsl -d Ubuntu-24.04
```

```bash
cd ~/openbmc/meta-phytium-test
find . -type f | sort          # 看层里全部文件（28 个）
```

### 看内核配置改了什么（最直观）

```bash
cd ~/openbmc
diff -u ~/ref/ourbmc-2607/meta-phytium/recipes-kernel/linux/linux-phytium/phytium-6.6.y/defconfig \
        meta-phytium-test/recipes-kernel/linux/linux-phytium/defconfig
```

### 看单个文件

```bash
cat  ~/openbmc/meta-phytium-test/conf/machine/e2ps23.conf
cat  ~/openbmc/meta-phytium-test/recipes-bsp/u-boot/u-boot-fw-utils-phytium-sdk_2022.01.bb
grep -n 'MACHINE}\|do_patch' ~/openbmc/meta-phytium-test/recipes-kernel/linux/linux-phytium_6.6.bb
```

### 注意：层目前不在 git 管理下

```bash
cd ~/openbmc && git status --porcelain
# ?? meta-phytium-test/        ← 整个层是"未跟踪"，所以 git diff 看不到层内改动
```

想让以后每次改动都能 `git diff` 追溯，给层单独建一个仓库即可：

```bash
cd ~/openbmc/meta-phytium-test
git init && git add -A && git commit -m "Initial import of Phytium E2000 minimal BSP"
```

之后改完任何文件，`git diff` / `git status` 就能直接看差异了。

---

## 七、产物与验证

```
~/openbmc/build/e2ps23/tmp/deploy/images/e2ps23/
├── obmc-phosphor-image-e2ps23-*.static.mtd   67,108,864 字节（64 MB 整片 flash）
├── u-boot-phytium.bin                         2,008,160 字节 = PBF 1,572,864 + U-Boot 435,296
└── fitImage                                   7,451,640 字节（内核 + initramfs + dtb）
```

一键重编：

```bash
~/bin/obmc-build.sh e2ps23          # 拉上游 + 构建
~/bin/obmc-build.sh e2ps23 -n       # 不联网，增量构建
```
