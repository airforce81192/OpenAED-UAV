# 上传到 GitHub

请将本目录（包含本文件的仓库根目录）作为GitHub仓库内容。不要将上一级原始项目整体上传：原目录另有私人网络配置、比赛个人材料和大量素材。

## 上传范围

公开目录包含筛选后的源码、文档、MIT许可证和示例配置。原始压缩包、比赛文档、证件照片、音视频、第三方库、安装程序和飞控固件二进制均不在发布目录中。

请保留 `.gitignore`、`.gitattributes` 和 `.env.example` 等点开头的文件。`secrets.h`、`.env`、缓存和编译产物已忽略；不要强制添加这些文件。`.gitignore` 仅影响Git操作，手动网页上传文件时仍需自行选对目录和文件。

## 使用 Git 推送

1. 在GitHub创建一个空仓库，例如 `tianliang`。创建时不再自动生成README、许可证或`.gitignore`，因为这些文件已包含在这里。
2. 在整理后的 `github-release` 目录打开终端，执行：

```powershell
git init -b main
git add .
git status --short
git diff --cached --stat
git commit -m "Prepare Tianliang experimental source release"
```

3. 将地址中的用户名与仓库名换成自己的，再执行：

```powershell
git remote add origin https://github.com/YOUR_USERNAME/tianliang.git
git push -u origin main
```

如果终端提示缺少Git用户名或邮箱，按自己的GitHub提交身份配置后再提交；不要直接复制他人的姓名或邮箱。远程仓库若已有提交，先确认现有内容再合并，不要直接强制推送覆盖。

首次公开前确认暂存区中没有 `secrets.h`、私人日志或个人材料，并保留README中的“综合代码未试验”说明。

## 使用网页上传

也可以把本仓库目录内的内容上传到GitHub空仓库，保持目录结构。不要只上传一个源码ZIP并把它当成已展开的仓库；ZIP是本地备份与传输副本。

## 推荐仓库简介

```text
天梁计划：Arduino / ESP32 无人机控制、GPS/磁力计导航与远程坐标下发实验。包含模块示例和未验证的综合草稿，供学习与改进。
```

可用主题词：`arduino`、`esp32`、`esp8266`、`drone`、`gps`、`bmm150`、`experimental`。

本次整理只准备本地公开文件，没有创建远程仓库、提交或推送。
