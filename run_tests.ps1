# run_tests.ps1 - configure, build and run all C++ tests with one command.
# Usage (from the project root):  powershell -ExecutionPolicy Bypass -File .\run_tests.ps1
$cpp = Join-Path $PSScriptRoot "cpp"
$build = Join-Path $cpp "build"

cmake -S $cpp -B $build -G "MinGW Makefiles"
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

cmake --build $build
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

ctest --test-dir $build --output-on-failure
exit $LASTEXITCODE