pushd %~dp0

protoc.exe -I=./ --cpp_out=./ ./Protocol.proto
IF ERRORLEVEL 1 PAUSE

GenPackets.exe --path=./Protocol.proto --output=ClientPacketHandler --recv=C_ --send=S_

XCOPY /Y Protocol.pb.h	"../../../GameServer/Protocol"
XCOPY /Y Protocol.pb.cc	"../../../GameServer/Protocol"
XCOPY /Y ClientPacketHandler.h "../../../GameServer/Protocol"

DEL /Q /F *.pb.h
DEL /Q /F *.pb.cc
DEL /Q /F *.h

PAUSE