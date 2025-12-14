# Run tests

rm -rf build
mkdir build
cd build
cmake ..
make all

# Run all tests in VSCode

Open this directory with VSCode.
Shift+Ctrl+P
Tasks: Run Test Task

# Run all tests in VSCode

Open this directory with VSCode.
Shift+Ctrl+P
Test: Debug All Tests

# Run/Debug specific test

.vscode/tasks.jsonの以下を編集。

            "args": ["--gtest_filter=*"],

以下のように変更。

            "args": ["--gtest_filter=ButtonTest.onButtonPressedWhenIdle"],
