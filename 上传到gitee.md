# 上传到 Gitee 仓库步骤

## 仓库地址
https://gitee.com/tydfgt/anzhuo.git

## 方式一：HTTPS（推荐，需输入用户名密码）

```bash
cd /home/cedar/anzhuo

# 如果还没设置远程地址
git remote add origin https://gitee.com/tydfgt/anzhuo.git

# 如果已设置但地址不对，先改一下
git remote set-url origin https://gitee.com/tydfgt/anzhuo.git

# 推送
git push -u origin master
```

推送时会提示输入 Gitee 用户名和密码。

## 方式二：SSH（免密，需先配置 SSH 公钥）

1. 在 Gitee 添加 SSH 公钥：https://gitee.com/profile/sshkeys
2. 然后执行：

```bash
cd /home/cedar/anzhuo
git remote set-url origin git@gitee.com:tydfgt/anzhuo.git
git push -u origin master
```

## 补充说明

- 当前分支：`master`
- 已有 1 个 commit（Initial commit）
- 包含 550 个文件，约 23k 行新增

> 建议：推送前可以加个 `.gitignore` 排除 `.gradle/`、`build/` 等构建产物，减小仓库体积。
