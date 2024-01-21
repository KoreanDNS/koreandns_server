#pragma once
#include <Windows.h>

//////////////////////////////////////////////////////////////////////////////
// CpuUsage CPUTime(); //CPUTime(hProcess)
//
// while (1)
// {
//   CPUTime.UpdateCpuTime();
//   wprintf(L"Processor: %f / Process: %f \n", CPUTime.ProcessorTotal(), CPUTime.ProcessTotal());
//   wprintf(L"ProcessorKernel:%f / ProcessKernel: %f \n", CPUTime.ProcessorKernel(), CPUTime.ProcessKernel());
//   wprintf(L"ProcessUser:%f / ProcessUser : %f \n", CPUTime.ProcessorKernel(), CPUTime.Processkernel());
//   Sleep(1000);
// }
//////////////////////////////////////////////////////////////////////////////

class CpuUsage
{
private:
  HANDLE _hProcess;
  int _iNumberOfProcessors;

  float _fProcessorTotal;
  float _fProcessorUser;
  float _fProcessorKernel;

  float _fProcessTotal;
  float _fProcessUser;
  float _fProcessKernel;

  ULARGE_INTEGER _ftProcessor_LastKernel;
  ULARGE_INTEGER _ftProcessor_LastUser;
  ULARGE_INTEGER _ftProcessor_LastIdle;

  ULARGE_INTEGER _ftProcess_LastKernel;
  ULARGE_INTEGER _ftProcess_LastUser;
  ULARGE_INTEGER _ftProcess_LastTime;

public:
  //--------------------------------------------------------------------
  // 생성자, 확인대상 프로세스 핸들. 미입력시 자기 자신.
  //--------------------------------------------------------------------
  CpuUsage(HANDLE hProcess = INVALID_HANDLE_VALUE);

  void UpdateCpuTime(void);

  float ProcessorTotal(void);
  float ProcessorUser(void);
  float ProcessorKernel(void);

  float ProcessTotal(void);
  float ProcessUser(void);
  float ProcessKernel(void);
};