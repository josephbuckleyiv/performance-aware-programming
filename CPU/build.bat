@echo off

mkdir ..\build
pushd ..\build
cl.exe  ..\cpu\main.cpp
popd

