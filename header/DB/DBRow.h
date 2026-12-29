#ifndef _SM_DB_DBROW
#define _SM_DB_DBROW
#include "Data/StringMapNN.hpp"
#include "Data/Timestamp.h"
#include "DB/DBReader.h"
#include "DB/TableDef.h"

namespace DB
{
	class DBRow
	{
	public:
		typedef enum
		{
			DT_UNKNOWN,
			DT_INT64,
			DT_DATETIME,
			DT_STRING,
			DT_DOUBLE,
			DT_VECTOR,
			DT_BINARY
		} DataType;

	private:
		union FieldData
		{
			Int64 iVal;
			Data::Timestamp ts;
			Optional<Text::String> str;
			Double dVal;
			Optional<Math::Geometry::Vector2D> vec;
			UnsafeArrayOpt<UInt8> bin;
		};

		struct Field
		{
			ColDef *def;
			Bool committedNull;
			FieldData committedData;
			Bool currentChanged;
			Bool currentNull;
			FieldData currentData;
		};
	private:
		NN<TableDef> table;
		Data::StringMapNN<Field> dataMap;

		static void __stdcall FreeField(NN<Field> field);
		static DataType GetDataType(NN<Field> field);

		Bool SetFieldNull(NN<Field> field);
		Bool SetFieldStr(NN<Field> field, Text::CString strValue);
		Bool SetFieldInt64(NN<Field> field, Int64 intValue);
		Bool SetFieldDouble(NN<Field> field, Double dblValue);
		Bool SetFieldDate(NN<Field> field, const Data::Timestamp &ts);
		Bool SetFieldVector(NN<Field> field, Optional<Math::Geometry::Vector2D> vec);
		Bool SetFieldBinary(NN<Field> field, UnsafeArrayOpt<const UInt8> buff, UIntOS buffSize);

		Bool IsFieldNull(NN<Field> field) const;
		Optional<Text::String> GetFieldStr(NN<Field> field) const;
		Int64 GetFieldInt64(NN<Field> field) const;
		Double GetFieldDouble(NN<Field> field) const;
		Data::Timestamp GetFieldDate(NN<Field> field) const;
		Optional<Math::Geometry::Vector2D> GetFieldVector(NN<Field> field) const;
		UnsafeArrayOpt<const UInt8> GetFieldBinary(NN<Field> field, OutParam<UIntOS> buffSize) const;

	public:
		DBRow(NN<TableDef> table);
		~DBRow();

		Bool SetByReader(NN<DB::DBReader> r, Bool commit);

		DB::ColDef *GetFieldType(Text::CStringNZ fieldName) const;
		DataType GetFieldDataType(Text::CStringNZ fieldName) const;
		Bool SetValueNull(Text::CStringNZ fieldName);
		Bool SetValueStr(Text::CStringNZ fieldName, Text::CString strValue);
		Bool SetValueInt64(Text::CStringNZ fieldName, Int64 intValue);
		Bool SetValueDouble(Text::CStringNZ fieldName, Double dblValue);
		Bool SetValueDate(Text::CStringNZ fieldName, const Data::Timestamp &ts);
		Bool SetValueVector(Text::CStringNZ fieldName, Optional<Math::Geometry::Vector2D> vec);
		Bool SetValueBinary(Text::CStringNZ fieldName, UnsafeArrayOpt<const UInt8> buff, UIntOS buffSize);

		Bool IsNull(Text::CStringNZ fieldName) const;
		Optional<Text::String> GetValueStr(Text::CStringNZ fieldName) const;
		Int64 GetValueInt64(Text::CStringNZ fieldName) const;
		Double GetValueDouble(Text::CStringNZ fieldName) const;
		Data::Timestamp GetValueDate(Text::CStringNZ fieldName) const;
		Optional<Math::Geometry::Vector2D> GetValueVector(Text::CStringNZ fieldName) const;
		UnsafeArrayOpt<const UInt8> GetValueBinary(Text::CStringNZ fieldName, OutParam<UIntOS> buffSize) const;

		void Commit();
		void Rollback();

		Bool GetSinglePKI64(OutParam<Int64> key) const;
		void ToString(NN<Text::StringBuilderUTF8> sb) const;
		void AppendTableName(NN<Text::StringBuilderUTF8> sb) const;
		void AppendVarNameForm(NN<Text::StringBuilderUTF8> sb, UnsafeArray<const UTF8Char> colName) const;

		NN<TableDef> GetTableDef();
	};
}
#endif
