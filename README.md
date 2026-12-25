# MiniGallery-PBL — 迷你三维展厅

**主题：冬日林间微展厅**  
**小组：姚余喆（单人组）**  
**课程：计算机图形学原理 PBL**

## 仓库地址

https://github.com/Jungle3748096/MiniGallery-PBL

## 项目简介

本仓库用于《迷你三维展厅》PBL 的开题、开发与实验记录。计划在统一场景状态上实现：

- 漫游与二维小地图（Bézier 路线、暂停、回到停靠点 S）
- 3 个 OBJ 展品：雪球、礼盒、暖炉
- 双三次 Bézier 自由曲面雪棚
- 带纹理接影面、可移动挡光雪松、可调点光源
- 自编 CPU 光栅化管线：变换、六平面裁剪、Z-buffer、纹理、光照、阴影
- 同相机位置 CPU 光追：主射线、阴影射线、一次镜面间接光

## 本周（第 15 周）完成内容

- [x] 完成 PBL 开题计划（场景草图、三个对照实验、单人组分工）
- [x] 创建 GitHub 代码仓库并完成首次提交
- [x] 准备当前概念 demo：冬日林间树与雪人场景（TreeScene）
- [x] 整理项目说明和当前运行结果

> 当前 demo 是开题阶段的概念场景，用于验证纹理、光照和阴影方向；OBJ 展品、Bézier 雪棚和 CPU 光追尚未并入正式工程，将在第 16 周完成。

## 目录结构

```text
MiniGallery-PBL/
├─ README.md
├─ docs/
│  ├─ 迷你三维展厅_PBL开题计划.docx
│  ├─ 迷你三维展厅_PBL开题计划.pdf
│  ├─ pbl_scene.png
│  ├─ 实验报告模板.docx
│  └─ 第15周上机任务.md
├─ demo/TreeScene/
│  ├─ main.cpp
│  ├─ TreeScene.sln
│  ├─ TreeScene.vcxproj
│  ├─ output.ppm
│  ├─ output.png
│  └─ 设计说明.txt
└─ screenshots/
   └─ run_effect.png
```

## 查看计划

打开：

```text
docs/迷你三维展厅_PBL开题计划.pdf
```

或可编辑版：

```text
docs/迷你三维展厅_PBL开题计划.docx
```

场景草图单独查看：

```text
docs/pbl_scene.png
```

## 运行当前 demo

用 Visual Studio 打开：

```text
demo/TreeScene/TreeScene.sln
```

选择 `Release | x64`，按 `Ctrl+F5`。程序会在当前目录生成 `output.ppm`。

也可以直接查看：

```text
demo/TreeScene/output.png
```

## 查看 Git 提交记录

在本目录打开终端：

```bash
git log --graph --oneline --decorate --all
git log --stat
```

提交记录截图见第 15 周提交材料。

## 下一阶段计划（第 16 周）

1. 接入 3 个 OBJ 展品和 Bézier 雪棚，完成统一 scene 结构。
2. 接入可移动挡光物、可调光源和阴影贴图，支持 Flat/Gouraud/Phong 切换。
3. 从停靠点 S 导出相机与场景状态，实现 CPU 主射线、阴影射线和一次镜面反射。
4. 复跑 E1/E2/E3，按照实验记录模板填写预测、实测、证据和复验。

## 负责人

| 模块 | 负责人 |
|---|---|
| 漫游与二维导航 | 姚余喆 |
| 三维场景与可见性 | 姚余喆 |
| 交互式光照 | 姚余喆 |
| 同相机 CPU 光追与实验 | 姚余喆 |
