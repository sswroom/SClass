#ifndef _SM_DB_MDBFILECONN
#define _SM_DB_MDBFILECONN
#include "DB/DBTool.h"
#include "DB/ODBCConn.h"

namespace DB
{
	class MDBFileConn : public DB::ODBCConn
	{
	public:
		MDBFileConn(Text::CStringNZ fileName, NN<IO::LogTool> log, UInt32 codePage, Text::CString uid, Text::CString pwd);
	public:
		static Bool CreateMDBFile(Text::CStringNZ fileName);
		static Optional<DBTool> CreateDBTool(NN<Text::String> fileName, NN<IO::LogTool> log, Text::CString logPrefix);
		static Optional<DBTool> CreateDBTool(Text::CStringNZ fileName, NN<IO::LogTool> log, Text::CString logPrefix);
	};
}
#endif
