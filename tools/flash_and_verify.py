#!/usr/bin/env python3
"""
DAPLink 烧录与验证脚本
用法:
    python flash_and_verify.py                      # 烧录 + 验证
    python flash_and_verify.py --no-flash            # 只验证不烧录
    python flash_and_verify.py --target stm32f103c8  # 指定目标芯片型号
"""

import subprocess
import sys
import time
import os
import json

# ---------- 配置 ----------
PROJECT_DIR = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ELF_FILE    = os.path.join(PROJECT_DIR, "build", "Debug", "daplink.elf")
BIN_FILE    = os.path.join(PROJECT_DIR, "build", "Debug", "daplink.bin")
FLASH_ADDR  = "0x08000000"

# STM32CubeProgrammer 路径
CUBE_PROG_CLI = "D:/soft2/STM32CubeProgrammer/bin/STM32_Programmer_CLI.exe"


def run_cmd(cmd, timeout=30, cwd=None):
    """运行命令并返回 (returncode, stdout, stderr)"""
    try:
        r = subprocess.run(cmd, capture_output=True, text=True, timeout=timeout, cwd=cwd)
        return r.returncode, r.stdout, r.stderr
    except FileNotFoundError:
        return -1, "", f"命令未找到: {cmd[0]}，请确认已安装"
    except subprocess.TimeoutExpired:
        return -1, "", "命令超时"


def check_tools():
    """检查必要工具是否可用"""
    tools = {
        CUBE_PROG_CLI: "STM32CubeProgrammer (已配置路径)",
        "pyocd":       "pyOCD (pip install pyocd)",
    }
    missing = []
    for tool, hint in tools.items():
        if not os.path.exists(tool):
            missing.append(f"  {os.path.basename(tool):12s} → {hint}")
    return missing


def find_stlink():
    """检测连接的 ST-Link 调试器 (通过 STM32_Programmer_CLI)"""
    print("\n[1/4] 检测 ST-Link 调试器...")
    rc, out, err = run_cmd([CUBE_PROG_CLI, "-c", "port=SWD", "--list"], timeout=15)
    if "ST-Link" in out or "ST-LINK" in out or "DEBUG" in out.upper():
        print(f"      输出: {out.strip()[:200]}")
        print("      ✅ ST-Link 已连接")
        return True
    else:
        print("      ❌ 未检测到 ST-Link")
        print("         请确认:")
        print("           - ST-Link 已插入 USB")
        print("           - 目标板已上电")
        print("           - SWD 线已连接 (SWCLK, SWDIO, GND)")
        print(f"         调试输出: {err[:200] if err else out[:200]}")
        return False


def build_firmware():
    """编译固件"""
    print("\n[2/4] 编译固件...")

    # 确保 build 目录已配置
    ninja_file = os.path.join(PROJECT_DIR, "build", "Debug", "build.ninja")
    if not os.path.exists(ninja_file):
        print("      配置 CMake...")
        rc1, _, err1 = run_cmd(["cmake", "--preset", "Debug"], timeout=60, cwd=PROJECT_DIR)
        if rc1 != 0:
            print(f"      ❌ CMake 配置失败:\n{err1}")
            return False

    rc, out, err = run_cmd(["cmake", "--build", "--preset", "Debug"],
                           timeout=120, cwd=PROJECT_DIR)
    if rc != 0:
        print("      ❌ 编译失败:")
        for line in (out + err).split('\n'):
            if 'error:' in line.lower():
                print(f"         {line.strip()}")
        return False

    if not os.path.exists(ELF_FILE):
        print(f"      ❌ 未找到 {ELF_FILE}")
        return False

    # 生成 .bin 文件 (st-flash 需要 bin)
    rc2, _, _ = run_cmd([
        "arm-none-eabi-objcopy", "-O", "binary",
        ELF_FILE, BIN_FILE
    ])
    if rc2 != 0 or not os.path.exists(BIN_FILE):
        print("      ❌ 生成 .bin 文件失败")
        return False

    elf_size = os.path.getsize(ELF_FILE)
    bin_size = os.path.getsize(BIN_FILE)
    print(f"      ✅ 编译成功")
    print(f"         ELF: {elf_size/1024:.1f} KB")
    print(f"         BIN: {bin_size/1024:.1f} KB")
    return True


def flash_firmware():
    """通过 STM32CubeProgrammer 烧录固件到 STM32H750"""
    print(f"\n[3/4] 烧录固件到 H750 (SWD)...")
    rc, out, err = run_cmd([
        CUBE_PROG_CLI, "-c", "port=SWD",
        "-w", BIN_FILE, FLASH_ADDR,
        "-s"
    ], timeout=60)

    if rc == 0 and ("Download" in out or "Program" in out or "ok" in out.lower()):
        print("      ✅ 烧录成功!")
        return True
    else:
        print("      ❌ 烧录失败:")
        for line in (out + err).split('\n'):
            if line.strip():
                print(f"         {line.strip()}")
        return False


def verify_daplink(target_chip=None):
    """验证 DAPLink 是否正常枚举和工作"""
    print("\n[4/4] 验证 CMSIS-DAP v2 调试器...")

    # 等待 USB 枚举
    print("      等待 USB 枚举 (3 秒)...")
    time.sleep(3)

    # 使用 pyOCD 列表检测
    rc, out, err = run_cmd(["pyocd", "list"])

    if rc != 0:
        print("      ❌ pyOCD 命令失败")
        return False

    print(f"      pyOCD 输出:\n{out}")

    if "daplink" in out.lower() or "cmsis-dap" in out.lower() or "winusb" in out.lower():
        print("      ✅ CMSIS-DAP v2 设备已检测到!")
    else:
        print("      ❌ 未检测到 DAPLink 设备")
        print("         请检查:")
        print("           - USB 线已连接")
        print("           - Windows 已用 Zadig 安装 WinUSB 驱动")
        print("           - 设备管理器中有 'WinUSB Device' 或 'CMSIS-DAP'")
        return False

    # 如果指定了目标芯片，尝试连接
    if target_chip:
        print(f"\n      尝试连接目标芯片 ({target_chip})...")
        # 先用列表看有没有目标
        rc2, out2, _ = run_cmd(["pyocd", "list", "--target"])
        print(f"      目标列表:\n{out2}")

        # 尝试读取 IDCODE
        print(f"      读取 {target_chip} IDCODE...")
        rc3, out3, err3 = run_cmd([
            "pyocd", "info", "--target", target_chip
        ], timeout=15)

        if "IDCODE" in out3 or "Unique ID" in out3:
            print(f"      ✅ 成功连接到目标芯片!")
            for line in out3.split('\n'):
                if 'idcode' in line.lower() or 'unique' in line.lower() or 'target' in line.lower():
                    print(f"         {line.strip()}")
        else:
            print(f"      ⚠️ 未能连接目标芯片")
            print(f"         {err3[:200] if err3 else out3[:200]}")

    return True


def main():
    print("=" * 55)
    print("  DAPLink 烧录与验证工具")
    print("=" * 55)

    # 解析参数
    no_flash = "--no-flash" in sys.argv
    target_chip = None
    for arg in sys.argv:
        if arg.startswith("--target="):
            target_chip = arg.split("=", 1)[1]

    # 检查工具链
    print("\n检查必要工具...")
    missing = check_tools()
    if missing:
        print("❌ 缺少以下工具:")
        for m in missing:
            print(f"   {m}")
        sys.exit(1)
    print("   ✅ 必要工具已就绪")

    # 检查 ST-Link
    if not find_stlink():
        sys.exit(1)

    # 编译
    if not build_firmware():
        sys.exit(1)

    # 烧录
    if not no_flash:
        if not flash_firmware():
            print("\n⚠️  烧录失败。是否继续验证? (按 Ctrl+C 取消)")
            try:
                input()
            except KeyboardInterrupt:
                sys.exit(1)

    # 验证
    verify_daplink(target_chip)

    print("\n" + "=" * 55)
    print("  完成!")
    print("=" * 55)


if __name__ == "__main__":
    main()
