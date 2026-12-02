// Copyright © Unbroken AB
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include <Mib/Core/Core>
#include <Mib/Log/Log>
#include <Mib/Log/Destinations>

namespace
{
	using namespace NMib;
	using namespace NMib::NFile;
	using namespace NMib::NStr;
	using namespace NMib::NTest;

	struct CFileLogger_Tests : public NTest::CTest
	{
		void f_DoTests();
	};

	void CFileLogger_Tests::f_DoTests()
	{
#if DMibSysLogSeverities
		// The tests use the default severities of the file log. Running them with MalterlibFileLogSeverities set to exclude errors is not supported.
		DMibTestSuite("FailedWrites")
		{
			// Only this suite uses the directory, and the suite lock of the deployment keeps two runs of the suite from overlapping.
			CStr RootPath = CFile::fs_GetProgramDirectory() / "LogFileLoggerTest";
			if (CFile::fs_FileExists(RootPath))
				CFile::fs_DeleteDirectoryRecursive(RootPath);
			CFile::fs_CreateDirectory(RootPath);
			fg_TestAddCleanupPath(RootPath);

			DMibTestCategory("WriteFails")
			{
				CStr ReadOnlyPath = RootPath / "ReadOnly.log";
				CFile::fs_WriteStringToFile(ReadOnlyPath, "", false);

				NLog::CLogFile LogFile;
				LogFile.m_Directory = RootPath;
				LogFile.m_Filename = "Recovered.log";
				LogFile.m_File.f_Open(ReadOnlyPath, EFileOpen_Read | EFileOpen_ShareAll);

				NLog::CLogger Logger;
				Logger.f_PushGlobalDestination(NLog::CFileLogger(&LogFile), false);

				NLog::CLogLocationTag Location = DLogLocTag;
				NLog::CLogStr Message = "Lost entry";
				static_assert(noexcept(Logger.f_Log(Location, NLog::ESeverity_Error, Message)));

				Logger.f_Log(Location, NLog::ESeverity_Error, Message);
				Logger.f_Log(Location, NLog::ESeverity_Error, Message);
				DMibExpect(LogFile.m_nUnwrittenEntries, ==, 2);

				LogFile.m_File.f_Close();

				{
					DMibTestPath("FilteredEntry");

					// An entry that the file's filters drop leaves the count for the next written entry to report.
					NLog::CFileLogger FileLogger(&LogFile);
					NContainer::TCVector<CStr> FilteredOperations = {"DisableStdErrLogger"};
					FileLogger(0, NTime::CTime::fs_NowUTC(), NLog::ESeverity_Error, "Filtered entry", {}, FilteredOperations, Location);
					DMibExpect(LogFile.m_nUnwrittenEntries, ==, 2);
				}

				Logger.f_Log(DLogLocTag, NLog::ESeverity_Error, "Written entry");
				DMibExpect(LogFile.m_nUnwrittenEntries, ==, 0);

				CStr Contents = CFile::fs_ReadStringFromFile(RootPath / "Recovered.log", true);
				DMibExpect(Contents.f_Find("2 log entries were not written to this file"), >=, 0);
				DMibExpect(Contents.f_Find("Lost entry"), <, 0);
				DMibExpect(Contents.f_Find("Filtered entry"), <, 0);
				DMibExpect(Contents.f_Find("Written entry"), >, Contents.f_Find("2 log entries were not written to this file"));
			};

			DMibTestCategory("OpenFails")
			{
				CStr NotADirectory = RootPath / "NotADirectory";
				CFile::fs_WriteStringToFile(NotADirectory, "", false);

				NLog::CLogFile LogFile;
				LogFile.m_Directory = NotADirectory / "Logs";
				LogFile.m_Filename = "Unopened.log";

				NLog::CFileLogger FileLogger(&LogFile);
				NTime::CTime Time = NTime::CTime::fs_NowUTC();
				NLog::CLogStr Message = "Lost entry";
				NContainer::TCVector<CStr> Categories;
				NContainer::TCVector<CStr> Operations;
				NLog::CLogLocationTag Location = DLogLocTag;
				static_assert(noexcept(FileLogger(0, Time, NLog::ESeverity_Error, Message, Categories, Operations, Location)));

				NContainer::TCVector<CStr> FilteredOperations = {"DisableStdErrLogger"};
				FileLogger(0, Time, NLog::ESeverity_Error, Message, Categories, FilteredOperations, Location);
				DMibExpect(LogFile.m_nUnwrittenEntries, ==, 0);

				FileLogger(0, Time, NLog::ESeverity_Error, Message, Categories, Operations, Location);
				DMibExpect(LogFile.m_nUnwrittenEntries, ==, 1);
			};
		};
#endif
	}
}

DMibTestRegister(CFileLogger_Tests, Malterlib::Log);
