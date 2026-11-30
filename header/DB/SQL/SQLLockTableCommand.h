#ifndef _SM_DB_SQLLOCKTABLECOMMAND
#define _SM_DB_SQLLOCKTABLECOMMAND
#include "Data/ArrayListNN.hpp"
#include "DB/SQL/SQLCommand.h"

namespace DB
{
	namespace SQL
	{
		class SQLLockTableCommand : public SQLCommand
		{
		public:
			enum class LockType
			{
				Read,
				LocalRead,
				Write
			};

			struct LockInfo
			{
				NN<Text::String> tableName;
				LockType lockType;
			};
		private:
			Bool multiple;
			Data::ArrayListNN<LockInfo> tables;

			static void __stdcall FreeLockInfo(NN<LockInfo> lockInfo);
		public:
			SQLLockTableCommand(Bool multiple);
			virtual ~SQLLockTableCommand();

			virtual CommandType GetCommandType() const;
			void AddTable(Text::CStringNN tableName, LockType lockType);
			Bool IsMultiple() const;
			UIntOS GetTableCount() const;
			Optional<LockInfo> GetTable(UIntOS index) const;
		};
	}
}
#endif
