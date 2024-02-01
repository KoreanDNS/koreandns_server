pushd %~dp0

protoc.exe -I=./ --cpp_out=./ ./Enum.proto
protoc.exe -I=./ --cpp_out=./ ./Struct.proto
protoc.exe -I=./ --cpp_out=./ ./Protocol.proto
IF ERRORLEVEL 1 PAUSE

GenPackets.exe --path=./Protocol.proto --output=ClientPacketHandler --recv=S_ --send=C_
GenPackets.exe --path=./Protocol.proto --output=ServerPacketHandler --recv=C_ --send=S_

XCOPY /Y Enum.pb.h	"../../../GameServer/Protocol"
XCOPY /Y Enum.pb.cc	"../../../GameServer/Protocol"
XCOPY /Y Protocol.pb.h	"../../../GameServer/Protocol"
XCOPY /Y Protocol.pb.cc	"../../../GameServer/Protocol"
XCOPY /Y Struct.pb.h	"../../../GameServer/Protocol"
XCOPY /Y Struct.pb.cc	"../../../GameServer/Protocol"
XCOPY /Y ServerPacketHandler.h "../../../GameServer/Protocol"

XCOPY /Y Enum.pb.h	"../../../DummyClient/Protocol"
XCOPY /Y Enum.pb.cc	"../../../DummyClient/Protocol"
XCOPY /Y Protocol.pb.h	"../../../DummyClient/Protocol"
XCOPY /Y Protocol.pb.cc	"../../../DummyClient/Protocol"
XCOPY /Y Struct.pb.h	"../../../DummyClient/Protocol"
XCOPY /Y Struct.pb.cc	"../../../DummyClient/Protocol"
XCOPY /Y ClientPacketHandler.h "../../../DummyClient/Protocol"

XCOPY /Y Enum.pb.h	"../../../../koreandns_client/S1/Source/S1/Network"
XCOPY /Y Enum.pb.cc	"../../../../koreandns_client/S1/Source/S1/Network"
XCOPY /Y Protocol.pb.h	"../../../../koreandns_client/S1/Source/S1/Network"
XCOPY /Y Protocol.pb.cc	"../../../../koreandns_client/S1/Source/S1/Network"
XCOPY /Y Struct.pb.h	"../../../../koreandns_client/S1/Source/S1/Network"
XCOPY /Y Struct.pb.cc	"../../../../koreandns_client/S1/Source/S1/Network"
XCOPY /Y ClientPacketHandler.h "../../../../koreandns_client/S1/Source/S1/Network"

DEL /Q /F *.pb.h
DEL /Q /F *.pb.cc
DEL /Q /F *.h

PAUSE