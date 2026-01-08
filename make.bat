@echo off
cd /d H:\apg-sgl\build
cmake --build . --config Release -- /p:PostBuildEventUseInBuild=false
cd /d H:\apg-sgl