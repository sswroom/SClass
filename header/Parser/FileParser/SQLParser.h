
#ifndef _SM_PARSER_FILEPARSER_SQLPARSER
#define _SM_PARSER_FILEPARSER_SQLPARSER
#include "DB/DBUtil.h"
#include "DB/SQL/SQLComment.h"
#include "DB/SQL/SQLFile.h"
#include "IO/FileParser.h"

namespace Parser
{
	namespace FileParser
	{
		class SQLParser : public IO::FileParser
		{
		private:
			DB::SQLType defSQLType;

			static Bool ParseSQLStatement(NN<DB::SQL::SQLFile> sqlFile, NN<Text::StringBuilderUTF8> sb, DB::SQLType sqlType, Bool lazyInsert);
			static void AddSQLLineComment(NN<DB::SQL::SQLFile> sqlFile, NN<Text::StringBuilderUTF8> comment, DB::SQL::SQLComment::CommentType type, DB::SQLType &sqlType);
		public:
			SQLParser();
			virtual ~SQLParser();

			virtual Int32 GetName();
			virtual void PrepareSelector(NN<IO::FileSelector> selector, IO::ParserType t);
			virtual IO::ParserType GetParserType();
			virtual Optional<IO::ParsedObject> ParseFileHdr(NN<IO::StreamData> fd, Optional<IO::PackageFile> pkgFile, IO::ParserType targetType, Data::ByteArrayR hdr);
			void SetDefaultSQLType(DB::SQLType sqlType);
		};
	}
}
#endif
