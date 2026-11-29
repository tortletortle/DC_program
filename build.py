import subprocess, os, sys, glob

ROOT = os.getcwd()
GCC = os.path.join(ROOT, 'toolchain', 'xpack', 'xpack-riscv-none-elf-gcc-15.2.0-1', 'bin', 'riscv-none-elf-gcc.exe')
OBJCOPY = os.path.join(ROOT, 'toolchain', 'xpack', 'xpack-riscv-none-elf-gcc-15.2.0-1', 'bin', 'riscv-none-elf-objcopy.exe')
SIZE = os.path.join(ROOT, 'toolchain', 'xpack', 'xpack-riscv-none-elf-gcc-15.2.0-1', 'bin', 'riscv-none-elf-size.exe')

SDK = os.path.join(ROOT, 'sdk', 'ch32v20x', 'EVT', 'EXAM', 'SRC')

INC = [
    os.path.join(ROOT, 'src'),
    os.path.join(SDK, 'Core'),
    os.path.join(SDK, 'Peripheral', 'inc'),
    os.path.join(SDK, 'Debug'),
]

CFLAGS = [
    '-march=rv32imac_zicsr_zifencei', '-mabi=ilp32',
    '-Wall', '-Wextra', '-O2', '-g',
    '-ffunction-sections', '-fdata-sections', '-fno-common',
    '-DCH32V20x_D6', '-DDEBUG', '-DUSE_STDPERIPH_DRIVER',
] + [f'-I{d}' for d in INC]

ASFLAGS = CFLAGS + ['-x', 'assembler-with-cpp']

SRCS_C = [
    'src/main.c', 'src/app.c', 'src/bsp.c', 'src/system_ch32v20x.c', 'src/ssd1306.c',
    os.path.join(SDK, 'Core', 'core_riscv.c'),
    os.path.join(SDK, 'Peripheral', 'src', 'ch32v20x_adc.c'),
    os.path.join(SDK, 'Peripheral', 'src', 'ch32v20x_gpio.c'),
    os.path.join(SDK, 'Peripheral', 'src', 'ch32v20x_rcc.c'),
    os.path.join(SDK, 'Peripheral', 'src', 'ch32v20x_usart.c'),
    os.path.join(SDK, 'Peripheral', 'src', 'ch32v20x_opa.c'),
    os.path.join(SDK, 'Peripheral', 'src', 'ch32v20x_i2c.c'),
    os.path.join(SDK, 'Peripheral', 'src', 'ch32v20x_misc.c'),
    os.path.join(SDK, 'Debug', 'debug.c'),
]
SRCS_S = [os.path.join(SDK, 'Startup', 'startup_ch32v20x_D6.S')]

os.makedirs('build', exist_ok=True)
objs = []
failed = []

for s in SRCS_C:
    o = os.path.join('build', os.path.basename(s) + '.o')
    cmd = [GCC] + CFLAGS + ['-c', s, '-o', o]
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode != 0:
        failed.append((s, r.stderr + r.stdout))
    objs.append(o)

for s in SRCS_S:
    o = os.path.join('build', os.path.basename(s) + '.o')
    cmd = [GCC] + ASFLAGS + ['-c', s, '-o', o]
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode != 0:
        failed.append((s, r.stderr + r.stdout))
    objs.append(o)

if failed:
    for s, err in failed:
        print('=== FAILED:', s)
        print(err[-4000:])
    sys.exit(1)

LDSCRIPT = os.path.join(SDK, 'Ld', 'Link.ld')
ELF = os.path.join('build', 'supercap_ups.elf')
MAP = os.path.join('build', 'supercap_ups.map')

cmd = [GCC, '-march=rv32imac_zicsr_zifencei', '-mabi=ilp32', '-nostartfiles',
       '-specs=nano.specs',
       '-T' + LDSCRIPT,
       '-Wl,--gc-sections', '-Wl,-Map=' + MAP, '-Wl,--cref',
       '-o', ELF] + objs
r = subprocess.run(cmd, capture_output=True, text=True)
if r.returncode != 0:
    print('=== LINK FAILED')
    print(r.stderr[-4000:])
    sys.exit(1)

print('=== LINK OK:', ELF)

for ext, outfmt in [('ihex', '.hex'), ('binary', '.bin')]:
    out = ELF.replace('.elf', outfmt)
    cmd = [OBJCOPY, '-O', ext, ELF, out]
    r = subprocess.run(cmd, capture_output=True, text=True)
    print(ext, '->', out, 'ok' if r.returncode == 0 else ('FAIL: ' + r.stderr[-500:]))

r = subprocess.run([SIZE, ELF], capture_output=True, text=True)
print('=== SIZE')
print(r.stdout)
