# libws 测试

Catch2 + CTest。默认只跑 `[core]`（无本机 MySQL / 无长跑 Timer / 不强制环回）。

| 目录 | 内容 |
| --- | --- |
| `unit/` | P0 真断言（ByteArray / RingBuffer / String / Event）+ smoke |
| `integration/` | `[net]` 环回、`[db]` 契约（默认 SKIP / CTest DISABLED） |
| `fixtures/` | DB schema 片段 |
| `src/` | legacy 演示包装（`[demo]` / `[legacy]`） |

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
# 等价：./build/bin/libws_tests "[core]"
```

可选：

```bash
./build/bin/libws_tests "[demo]"
./build/bin/libws_tests "[net]"
LIBWS_RUN_TIMER_TEST=1 ./build/bin/libws_tests "[timer]"
LIBWS_RUN_DB_TEST=1 LIBWS_MYSQL_DATABASE=testdb ./build/bin/libws_tests "[db]"
```
