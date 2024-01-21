pushd %~dp0
pyinstaller --onefile PacketGenerator.py
move /Y .\dist\PacketGenerator.exe ..\..\..\BinOut64\GenPackets.exe
mkdir ..\..\..\BinOut64\Templates
xcopy /Y .\Templates ..\..\..\BinOut64\Templates
@RD /S /Q .\build
@RD /S /Q .\dist
DEL /S /F /Q .\PacketGenerator.spec
PAUSE