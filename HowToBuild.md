# 如何编译

## Windows

### mingw-w64

1. 运行 `mingw-make.bat` 或 `mingw-remake.bat` 两者皆可。

   **额外要求**

   - `cmake >= 3.10`

   - `boost >= 1.89.0`

### MSVC

暂不支持

## Mac

暂不支持

## Linux

暂不支持

## 输出

可执行文件生成在 `./build/` 中，分为两部分组件。

组件 `client`

- 可执行文件 `client` 

  客户端本体。

- 可执行文件 `client_input` 

  用于文本输入。

组件 `server` 

- 可执行文件 `server` 

  服务器本体。