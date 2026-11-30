# 超级电容 UPS — 嘉立创 / 立创EDA PCB 源文件

本目录用于存档本项目的 PCB 设计（立创EDA 专业版 / EasyEDA Pro），便于他人查看、研究与复现。
固件源码在本仓库 `src/`，硬件设计也可参考 `supercap-ups` 仓库的 `hardware/kicad/`。

## 目录约定

```
hardware/eda/
├── project/   可编辑工程源文件（.epro）
├── gerber/    Gerber + 钻孔打包（.zip）
├── bom/       BOM 与坐标文件（.csv / .xlsx）
└── preview/   原理图 PDF、PCB 预览 PNG
```

## 需要导出哪些（按重要性）

| 优先级 | 文件 | 作用 | 放到 |
|---|---|---|---|
| 必须 | 工程源文件 `.epro` | 可编辑、可复现完整原理图 + PCB | `project/` |
| 强烈建议 | 原理图 PDF | 直接查看电路 | `preview/` |
| 强烈建议 | PCB 预览图 PNG（顶层 / 底层 / 丝印） | 快速看板子 | `preview/` |
| 建议 | Gerber + 钻孔 `.zip` | 可直接复现打样 | `gerber/` |
| 建议 | BOM `.csv` | 物料清单 | `bom/` |
| 建议 | 坐标文件 `.csv`（CPL / Pick&Place） | SMT 贴片 | `bom/` |

## 在立创EDA专业版里怎么导出

1. **工程源文件（最重要）**
   打开工程 → 顶部“文件(File) → 导出(Export) → 立创EDA专业版工程(.epro)”，
   或右键工程名 → 导出 → EasyEDA Pro 工程。得到 `.epro` 放入 `project/`。
2. **原理图 PDF**
   打开原理图 → 文件 → 导出 / 打印 → PDF（导出全部图页）→ `preview/`。
3. **PCB 预览图**
   打开 PCB → 文件 → 导出 → 图片(PNG)，分别导出顶层 / 底层 / 丝印 → `preview/`。
4. **Gerber + 钻孔**
   打开 PCB → 顶部“制造(Manufacture) → 生成 PCB 制造文件(Gerber)”，
   勾选钻孔、坐标、BOM 一并导出，得到 `.zip` → `gerber/`。
5. **BOM / 坐标**
   制造 → 导出 BOM（.csv）、导出坐标文件（.csv）→ `bom/`。

> 不同版本菜单文字可能略有差异；找不到时在“文件 / 制造”菜单里找“导出(Export)”。

## 命名建议

- `project/supercap_ups_vX.Y.epro`
- `gerber/supercap_ups_vX.Y_gerber.zip`
- `bom/supercap_ups_vX.Y_bom.csv`、`supercap_ups_vX.Y_cpl.csv`
- `preview/schematic_vX.Y.pdf`、`pcb_top.png`、`pcb_bottom.png`、`pcb_silk.png`

## 注意事项

- `.epro` / Gerber 是二进制文件，Git 看不到差异属正常；每定一版提交一次，别反复覆盖同名大文件。
- 单文件 > 100 MB 需使用 Git LFS。
- 不要把嘉立创订单私密信息、未授权的第三方工程包放进仓库。
