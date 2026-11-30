#ifndef _SM_DB_SQLUNLOCKTABLECOMMAND
#define _SM_DB_SQLUNLOCKTABLECOMMAND
#include "DB/SQL/SQLCommand.h"

namespace DB
{
	namespace SQL
	{
		class SQLUnlockTableCommand : public SQLCommand
		{
		private:
			Bool multiple;

		public:
			SQLUnlockTableCommand(Bool multiple);
			virtual ~SQLUnlockTableCommand();

			virtual CommandType GetCommandType() const;
			Bool IsMultiple() const;
		};
	}
}
#endif
