#ifndef _SM_DATA_QUERYCONDITIONS
#define _SM_DATA_QUERYCONDITIONS
#include "Data/ArrayListArr.hpp"
#include "Data/ArrayListNative.hpp"
#include "Data/ArrayListStringNN.h"
#include "Data/Condition.h"
#include "Data/ObjectGetter.h"
#include "Data/VariObject.h"
#include "DB/DBUtil.h"
#include "Text/CString.h"

namespace Data
{
	namespace Conditions
	{
		enum class ObjectType
		{
			QueryConditions,
			TimeBetween,
			Int32In,
			StringIn,
			StringNotIn,
			StringContains,
			StringEquals,
			StringNotEquals,
			StringLike,
			Boolean,
			BooleanAnd,
			BooleanOr,
			NumberField,
			TimeField,
			Int32Object,
			Int64Object,
			Float64Object,
			TimestampObject,
			NumberCondition,
			NumberBetween,
			TimeCondition,
			NullCondition
		};

		enum class DataType
		{
			Unknown,
			Boolean,
			Number,
			String,
			Time
		};

		enum class NumberType
		{
			F64,
			I64,
			I32,
			Null
		};

		class ConditionObject
		{
		public:
			virtual ~ConditionObject() {};

			virtual ObjectType GetType() const = 0;
			virtual DataType GetReturnType() const = 0;
			virtual NN<ConditionObject> Clone() const = 0;
			virtual Bool ToWhereClause(NN<Text::StringBuilderUTF8> sb, DB::SQLType sqlType, Int8 tzQhr, UIntOS maxDBItem) const = 0;
			virtual Bool CanWhereClause(UIntOS maxDBItem) const = 0;
			virtual void GetFieldList(NN<Data::ArrayListStringNN> fieldList) const = 0;
			virtual Bool HasField(Text::CStringNZ fieldName) const = 0;
		};

		class BooleanObject : public ConditionObject
		{
		public:
			virtual ~BooleanObject() {};

			virtual DataType GetReturnType() const { return DataType::Boolean; };
			virtual Bool Eval(NN<Data::VariObject> obj, OutParam<Bool> outVal) const = 0;
			virtual Bool Eval(NN<Data::ObjectGetter> getter, OutParam<Bool> outVal) const = 0;
			virtual Optional<BooleanObject> CreateFieldCondition(Text::CStringNZ fieldName) const = 0;
			virtual Bool MonthAffected(Int32 year, UInt8 month) const = 0;
			virtual Bool DayAffected(Int32 year, UInt8 month, UInt8 day) const = 0;
		};

		class NumberObject : public ConditionObject
		{
		public:
			virtual ~NumberObject() {};

			virtual DataType GetReturnType() const { return DataType::Number; };
			virtual NumberType GetNumberType(NN<Data::VariObject> obj) const = 0;
			virtual NumberType GetNumberType(NN<Data::ObjectGetter> getter) const = 0;
			virtual Bool EvalInt(NN<Data::VariObject> obj, OutParam<Int64> outVal) const = 0;
			virtual Bool EvalInt(NN<Data::ObjectGetter> getter, OutParam<Int64> outVal) const = 0;
			virtual Bool EvalDouble(NN<Data::VariObject> obj, OutParam<Double> outVal) const = 0;
			virtual Bool EvalDouble(NN<Data::ObjectGetter> getter, OutParam<Double> outVal) const = 0;
		};

		class StringObject : public ConditionObject
		{
		public:
			virtual ~StringObject() {};

			virtual DataType GetReturnType() const { return DataType::String; };
			virtual Optional<Text::String> Eval(NN<Data::VariObject> obj) const = 0;
			virtual Optional<Text::String> Eval(NN<Data::ObjectGetter> getter) const = 0;
		};

		class TimeObject : public ConditionObject
		{
		public:
			virtual ~TimeObject() {};

			virtual DataType GetReturnType() const { return DataType::Time; };
			virtual Data::Timestamp Eval(NN<Data::VariObject> obj) const = 0;
			virtual Data::Timestamp Eval(NN<Data::ObjectGetter> getter) const = 0;
		};

		class BooleanAnd : public BooleanObject
		{
		private:
			Data::ArrayListNN<BooleanObject> andList;

		public:
			BooleanAnd();
			virtual ~BooleanAnd();

			virtual ObjectType GetType() const { return ObjectType::BooleanAnd; }
			virtual NN<ConditionObject> Clone() const;
			virtual Bool ToWhereClause(NN<Text::StringBuilderUTF8> sb, DB::SQLType sqlType, Int8 tzQhr, UIntOS maxDBItem) const;
			Bool ToWhereClauseOrClient(NN<Text::StringBuilderUTF8> sb, DB::SQLType sqlType, Int8 tzQhr, UIntOS maxDBItem, NN<Data::ArrayListNN<BooleanObject>> clientConditions) const;
			virtual Bool CanWhereClause(UIntOS maxDBItem) const;
			virtual void GetFieldList(NN<Data::ArrayListStringNN> fieldList) const;
			virtual Bool HasField(Text::CStringNZ fieldName) const;
			virtual Bool Eval(NN<Data::VariObject> obj, OutParam<Bool> outVal) const;
			virtual Bool Eval(NN<Data::ObjectGetter> getter, OutParam<Bool> outVal) const;
			virtual Optional<BooleanObject> CreateFieldCondition(Text::CStringNZ fieldName) const;
			virtual Bool MonthAffected(Int32 year, UInt8 month) const;
			virtual Bool DayAffected(Int32 year, UInt8 month, UInt8 day) const;

			UIntOS GetCount() const;
			void AddAnd(NN<BooleanObject> obj);
		};

		class BooleanOr : public BooleanObject
		{
		private:
			Data::ArrayListNN<BooleanObject> orList;

		public:
			BooleanOr();
			virtual ~BooleanOr();

			virtual ObjectType GetType() const { return ObjectType::BooleanOr; }
			virtual NN<ConditionObject> Clone() const;
			virtual Bool ToWhereClause(NN<Text::StringBuilderUTF8> sb, DB::SQLType sqlType, Int8 tzQhr, UIntOS maxDBItem) const;
			virtual Bool CanWhereClause(UIntOS maxDBItem) const;
			virtual void GetFieldList(NN<Data::ArrayListStringNN> fieldList) const;
			virtual Bool HasField(Text::CStringNZ fieldName) const;
			virtual Bool Eval(NN<Data::VariObject> obj, OutParam<Bool> outVal) const;
			virtual Bool Eval(NN<Data::ObjectGetter> getter, OutParam<Bool> outVal) const;
			virtual Optional<BooleanObject> CreateFieldCondition(Text::CStringNZ fieldName) const;
			virtual Bool MonthAffected(Int32 year, UInt8 month) const;
			virtual Bool DayAffected(Int32 year, UInt8 month, UInt8 day) const;

			UIntOS GetCount() const;
			void AddOr(NN<BooleanObject> obj);
		};

		class NumberField : public NumberObject
		{
		private:
			NN<Text::String> fieldName;
		public:
			NumberField(Text::CStringNZ fieldName);
			NumberField(NN<Text::String> fieldName);
			virtual ~NumberField();

			virtual ObjectType GetType() const { return ObjectType::NumberField; }
			virtual NN<ConditionObject> Clone() const { NN<ConditionObject> cond; NEW_CLASSNN(cond, NumberField(this->fieldName)); return cond; }
			virtual Bool ToWhereClause(NN<Text::StringBuilderUTF8> sb, DB::SQLType sqlType, Int8 tzQhr, UIntOS maxDBItem) const;
			virtual Bool CanWhereClause(UIntOS maxDBItem) const { return true; }
			virtual void GetFieldList(NN<Data::ArrayListStringNN> fieldList) const { fieldList->Add(this->fieldName); }
			virtual Bool HasField(Text::CStringNZ fieldName) const { return this->fieldName->Equals(fieldName); }
			virtual NumberType GetNumberType(NN<Data::VariObject> obj) const;
			virtual NumberType GetNumberType(NN<Data::ObjectGetter> getter) const;
			virtual Bool EvalInt(NN<Data::VariObject> obj, OutParam<Int64> outVal) const;
			virtual Bool EvalInt(NN<Data::ObjectGetter> getter, OutParam<Int64> outVal) const;
			virtual Bool EvalDouble(NN<Data::VariObject> obj, OutParam<Double> outVal) const;
			virtual Bool EvalDouble(NN<Data::ObjectGetter> getter, OutParam<Double> outVal) const;

			static NumberType ToNumberType(NN<Data::VariItem> item);
		};

		class TimeField : public TimeObject
		{
		private:
			NN<Text::String> fieldName;
		public:
			TimeField(Text::CStringNZ fieldName);
			TimeField(NN<Text::String> fieldName);
			virtual ~TimeField();

			virtual ObjectType GetType() const { return ObjectType::TimeField; }
			virtual NN<ConditionObject> Clone() const { NN<ConditionObject> cond; NEW_CLASSNN(cond, TimeField(this->fieldName)); return cond; }
			virtual Bool ToWhereClause(NN<Text::StringBuilderUTF8> sb, DB::SQLType sqlType, Int8 tzQhr, UIntOS maxDBItem) const;
			virtual Bool CanWhereClause(UIntOS maxDBItem) const { return true; }
			virtual void GetFieldList(NN<Data::ArrayListStringNN> fieldList) const { fieldList->Add(this->fieldName); }
			virtual Bool HasField(Text::CStringNZ fieldName) const { return this->fieldName->Equals(fieldName); }
			virtual Data::Timestamp Eval(NN<Data::VariObject> obj) const;
			virtual Data::Timestamp Eval(NN<Data::ObjectGetter> getter) const;
		};

		class Int32Object : public NumberObject
		{
		private:
			Int32 val;
		public:
			Int32Object(Int32 val) { this->val = val; }
			virtual ~Int32Object() {}

			virtual ObjectType GetType() const { return ObjectType::Int32Object; }
			virtual NN<ConditionObject> Clone() const { NN<ConditionObject> cond; NEW_CLASSNN(cond, Int32Object(this->val)); return cond; }
			virtual Bool ToWhereClause(NN<Text::StringBuilderUTF8> sb, DB::SQLType sqlType, Int8 tzQhr, UIntOS maxDBItem) const { sb->AppendI32(this->val); return true; }
			virtual Bool CanWhereClause(UIntOS maxDBItem) const { return true; }
			virtual void GetFieldList(NN<Data::ArrayListStringNN> fieldList) const {}
			virtual Bool HasField(Text::CStringNZ fieldName) const { return false; }
			virtual NumberType GetNumberType(NN<Data::VariObject> obj) const { return NumberType::I32; }
			virtual NumberType GetNumberType(NN<Data::ObjectGetter> getter) const { return NumberType::I32; }
			virtual Bool EvalInt(NN<Data::VariObject> obj, OutParam<Int64> outVal) const { outVal.Set(this->val); return true; }
			virtual Bool EvalInt(NN<Data::ObjectGetter> getter, OutParam<Int64> outVal) const { outVal.Set(this->val); return true; }
			virtual Bool EvalDouble(NN<Data::VariObject> obj, OutParam<Double> outVal) const { outVal.Set(this->val); return true; }
			virtual Bool EvalDouble(NN<Data::ObjectGetter> getter, OutParam<Double> outVal) const { outVal.Set(this->val); return true; }
		};

		class Int64Object : public NumberObject
		{
		private:
			Int64 val;
		public:
			Int64Object(Int64 val) { this->val = val; }
			virtual ~Int64Object() {}

			virtual ObjectType GetType() const { return ObjectType::Int64Object; }
			virtual NN<ConditionObject> Clone() const { NN<ConditionObject> cond; NEW_CLASSNN(cond, Int64Object(this->val)); return cond; }
			virtual Bool ToWhereClause(NN<Text::StringBuilderUTF8> sb, DB::SQLType sqlType, Int8 tzQhr, UIntOS maxDBItem) const { sb->AppendI64(this->val); return true; }
			virtual Bool CanWhereClause(UIntOS maxDBItem) const { return true; }
			virtual void GetFieldList(NN<Data::ArrayListStringNN> fieldList) const {}
			virtual Bool HasField(Text::CStringNZ fieldName) const { return false; }
			virtual NumberType GetNumberType(NN<Data::VariObject> obj) const { return NumberType::I64; }
			virtual NumberType GetNumberType(NN<Data::ObjectGetter> getter) const { return NumberType::I64; }
			virtual Bool EvalInt(NN<Data::VariObject> obj, OutParam<Int64> outVal) const { outVal.Set(this->val); return true; }
			virtual Bool EvalInt(NN<Data::ObjectGetter> getter, OutParam<Int64> outVal) const { outVal.Set(this->val); return true; }
			virtual Bool EvalDouble(NN<Data::VariObject> obj, OutParam<Double> outVal) const { outVal.Set((Double)this->val); return true; }
			virtual Bool EvalDouble(NN<Data::ObjectGetter> getter, OutParam<Double> outVal) const { outVal.Set((Double)this->val); return true; }
		};


		class Float64Object : public NumberObject
		{
		private:
			Double val;
		public:
			Float64Object(Double val) { this->val = val; }
			virtual ~Float64Object() {}

			virtual ObjectType GetType() const { return ObjectType::Float64Object; }
			virtual NN<ConditionObject> Clone() const { NN<ConditionObject> cond; NEW_CLASSNN(cond, Float64Object(this->val)); return cond; }
			virtual Bool ToWhereClause(NN<Text::StringBuilderUTF8> sb, DB::SQLType sqlType, Int8 tzQhr, UIntOS maxDBItem) const { sb->AppendDouble(this->val); return true; }
			virtual Bool CanWhereClause(UIntOS maxDBItem) const { return true; }
			virtual void GetFieldList(NN<Data::ArrayListStringNN> fieldList) const {}
			virtual Bool HasField(Text::CStringNZ fieldName) const { return false; }
			virtual NumberType GetNumberType(NN<Data::VariObject> obj) const { return NumberType::F64; }
			virtual NumberType GetNumberType(NN<Data::ObjectGetter> getter) const { return NumberType::F64; }
			virtual Bool EvalInt(NN<Data::VariObject> obj, OutParam<Int64> outVal) const { outVal.Set(Math_Round(this->val)); return true; }
			virtual Bool EvalInt(NN<Data::ObjectGetter> getter, OutParam<Int64> outVal) const { outVal.Set(Math_Round(this->val)); return true; }
			virtual Bool EvalDouble(NN<Data::VariObject> obj, OutParam<Double> outVal) const { outVal.Set(this->val); return true; }
			virtual Bool EvalDouble(NN<Data::ObjectGetter> getter, OutParam<Double> outVal) const { outVal.Set(this->val); return true; }
		};

		class TimestampObject : public TimeObject
		{
		private:
			Data::Timestamp val;
		public:
			TimestampObject(Data::Timestamp val) { this->val = val; }
			virtual ~TimestampObject() {}

			virtual ObjectType GetType() const { return ObjectType::TimestampObject; }
			virtual NN<ConditionObject> Clone() const { NN<ConditionObject> cond; NEW_CLASSNN(cond, TimestampObject(this->val)); return cond; }
			virtual Bool ToWhereClause(NN<Text::StringBuilderUTF8> sb, DB::SQLType sqlType, Int8 tzQhr, UIntOS maxDBItem) const { UTF8Char sbuff[128]; UnsafeArray<UTF8Char> sptr = DB::DBUtil::SDBTS(sbuff, this->val, sqlType, tzQhr); sb->AppendP(sbuff, sptr); return true; }
			virtual Bool CanWhereClause(UIntOS maxDBItem) const { return true; }
			virtual void GetFieldList(NN<Data::ArrayListStringNN> fieldList) const {}
			virtual Bool HasField(Text::CStringNZ fieldName) const { return false; }
			virtual Data::Timestamp Eval(NN<Data::VariObject> obj) const { return this->val; }
			virtual Data::Timestamp Eval(NN<Data::ObjectGetter> getter) const { return this->val; }
		};

		class NumberCondition : public BooleanObject
		{
		private:
			NN<NumberObject> left;
			NN<NumberObject> right;
			CompareCondition cond;

			static Bool IntCompare(Int64 left, Int64 right, CompareCondition cond);
			static Bool FloatCompare(Double left, Double right, CompareCondition cond);
		public:
			NumberCondition(NN<NumberObject> left, NN<NumberObject> right, CompareCondition cond) { this->left = left; this->right = right; this->cond = cond; }
			virtual ~NumberCondition() { this->left.Delete(); this->right.Delete(); }

			virtual ObjectType GetType() const { return ObjectType::NumberCondition; }
			virtual NN<ConditionObject> Clone() const { NN<ConditionObject> cond; NEW_CLASSNN(cond, NumberCondition(NN<NumberObject>::ConvertFrom(this->left->Clone()), NN<NumberObject>::ConvertFrom(this->right->Clone()), this->cond)); return cond; }
			virtual Bool ToWhereClause(NN<Text::StringBuilderUTF8> sb, DB::SQLType sqlType, Int8 tzQhr, UIntOS maxDBItem) const;
			virtual Bool CanWhereClause(UIntOS maxDBItem) const { return this->left->CanWhereClause(maxDBItem) && this->right->CanWhereClause(maxDBItem); }
			virtual void GetFieldList(NN<Data::ArrayListStringNN> fieldList) const;
			virtual Bool HasField(Text::CStringNZ fieldName) const;
			virtual Bool Eval(NN<Data::VariObject> obj, OutParam<Bool> outVal) const;
			virtual Bool Eval(NN<Data::ObjectGetter> getter, OutParam<Bool> outVal) const;
			virtual Optional<BooleanObject> CreateFieldCondition(Text::CStringNZ fieldName) const;
			virtual Bool MonthAffected(Int32 year, UInt8 month) const;
			virtual Bool DayAffected(Int32 year, UInt8 month, UInt8 day) const;

			NN<NumberObject> GetLeft() const { return this->left; }
			NN<NumberObject> GetRight() const { return this->right; }
			CompareCondition GetCond() const { return this->cond; }
		};

		class NumberBetweenCondition : public BooleanObject
		{
		private:
			NN<NumberObject> left;
			NN<NumberObject> middle;
			NN<NumberObject> right;

		public:
			NumberBetweenCondition(NN<NumberObject> left, NN<NumberObject> middle, NN<NumberObject> right) { this->left = left; this->middle = middle; this->right = right; }
			virtual ~NumberBetweenCondition() { this->left.Delete(); this->middle.Delete(); this->right.Delete(); }

			virtual ObjectType GetType() const { return ObjectType::NumberBetween; }
			virtual NN<ConditionObject> Clone() const { NN<ConditionObject> cond; NEW_CLASSNN(cond, NumberBetweenCondition(NN<NumberObject>::ConvertFrom(this->left->Clone()), NN<NumberObject>::ConvertFrom(this->middle->Clone()), NN<NumberObject>::ConvertFrom(this->right->Clone()))); return cond; }
			virtual Bool ToWhereClause(NN<Text::StringBuilderUTF8> sb, DB::SQLType sqlType, Int8 tzQhr, UIntOS maxDBItem) const;
			virtual Bool CanWhereClause(UIntOS maxDBItem) const { return this->left->CanWhereClause(maxDBItem) && this->middle->CanWhereClause(maxDBItem) && this->right->CanWhereClause(maxDBItem); }
			virtual void GetFieldList(NN<Data::ArrayListStringNN> fieldList) const;
			virtual Bool HasField(Text::CStringNZ fieldName) const;
			virtual Bool Eval(NN<Data::VariObject> obj, OutParam<Bool> outVal) const;
			virtual Bool Eval(NN<Data::ObjectGetter> getter, OutParam<Bool> outVal) const;
			virtual Optional<BooleanObject> CreateFieldCondition(Text::CStringNZ fieldName) const;
			virtual Bool MonthAffected(Int32 year, UInt8 month) const;
			virtual Bool DayAffected(Int32 year, UInt8 month, UInt8 day) const;

			NN<NumberObject> GetLeft() const { return this->left; }
			NN<NumberObject> GetMiddle() const { return this->middle; }
			NN<NumberObject> GetRight() const { return this->right; }
		};

		class TimeCondition : public BooleanObject
		{
		private:
			NN<TimeObject> left;
			NN<TimeObject> right;
			CompareCondition cond;

			static Bool TSCompare(Data::Timestamp left, Data::Timestamp right, CompareCondition cond);
		public:
			TimeCondition(NN<TimeObject> left, NN<TimeObject> right, CompareCondition cond) { this->left = left; this->right = right; this->cond = cond; }
			virtual ~TimeCondition() { this->left.Delete(); this->right.Delete(); }

			virtual ObjectType GetType() const { return ObjectType::TimeCondition; }
			virtual NN<ConditionObject> Clone() const { NN<ConditionObject> cond; NEW_CLASSNN(cond, TimeCondition(NN<TimeObject>::ConvertFrom(this->left->Clone()), NN<TimeObject>::ConvertFrom(this->right->Clone()), this->cond)); return cond; }
			virtual Bool ToWhereClause(NN<Text::StringBuilderUTF8> sb, DB::SQLType sqlType, Int8 tzQhr, UIntOS maxDBItem) const;
			virtual Bool CanWhereClause(UIntOS maxDBItem) const { return this->left->CanWhereClause(maxDBItem) && this->right->CanWhereClause(maxDBItem); }
			virtual void GetFieldList(NN<Data::ArrayListStringNN> fieldList) const;
			virtual Bool HasField(Text::CStringNZ fieldName) const;
			virtual Bool Eval(NN<Data::VariObject> obj, OutParam<Bool> outVal) const;
			virtual Bool Eval(NN<Data::ObjectGetter> getter, OutParam<Bool> outVal) const;
			virtual Optional<BooleanObject> CreateFieldCondition(Text::CStringNZ fieldName) const;
			virtual Bool MonthAffected(Int32 year, UInt8 month) const;
			virtual Bool DayAffected(Int32 year, UInt8 month, UInt8 day) const;

			NN<TimeObject> GetLeft() const { return this->left; }
			NN<TimeObject> GetRight() const { return this->right; }
			CompareCondition GetCond() const { return this->cond; }
		};

		class FieldCondition : public BooleanObject
		{
		protected:
			NN<Text::String> fieldName;
		public:
			FieldCondition(Text::CStringNZ fieldName);
			FieldCondition(NN<Text::String> fieldName);
			virtual ~FieldCondition();

			virtual Bool Eval(NN<Data::VariObject> obj, OutParam<Bool> outVal) const;
			virtual Bool Eval(NN<Data::ObjectGetter> getter, OutParam<Bool> outVal) const;
			virtual Optional<BooleanObject> CreateFieldCondition(Text::CStringNZ fieldName) const;
			virtual void GetFieldList(NN<Data::ArrayListStringNN> fieldList) const;
			virtual Bool HasField(Text::CStringNZ fieldName) const;

			virtual Bool TestValid(NN<Data::VariItem> item) const = 0;
		};

		class TimeBetweenCondition : public FieldCondition
		{
		private:
			Data::Timestamp t1;
			Data::Timestamp t2;

		public:
			TimeBetweenCondition(Text::CStringNZ fieldName, const Data::Timestamp &t1, const Data::Timestamp &t2);
			virtual ~TimeBetweenCondition();

			virtual ObjectType GetType() const;
			virtual NN<ConditionObject> Clone() const { NN<ConditionObject> cond; NEW_CLASSNN(cond, TimeBetweenCondition(this->fieldName->ToCString(), this->t1, this->t2)); return cond; }
			virtual Bool ToWhereClause(NN<Text::StringBuilderUTF8> sb, DB::SQLType sqlType, Int8 tzQhr, UIntOS maxDBItem) const;
			virtual Bool CanWhereClause(UIntOS maxDBItem) const;
			virtual Bool TestValid(NN<Data::VariItem> item) const;
			virtual Bool MonthAffected(Int32 year, UInt8 month) const;
			virtual Bool DayAffected(Int32 year, UInt8 month, UInt8 day) const;
		};

		class Int32InCondition : public FieldCondition
		{
		private:
			Data::ArrayListNative<Int32> vals;

		public:
			Int32InCondition(Text::CStringNZ fieldName, NN<const Data::ArrayListNative<Int32>> val);
			virtual ~Int32InCondition();

			virtual ObjectType GetType() const;
			virtual NN<ConditionObject> Clone() const { NN<ConditionObject> cond; NEW_CLASSNN(cond, Int32InCondition(this->fieldName->ToCString(), this->vals)); return cond; }
			virtual Bool ToWhereClause(NN<Text::StringBuilderUTF8> sb, DB::SQLType sqlType, Int8 tzQhr, UIntOS maxDBItem) const;
			virtual Bool CanWhereClause(UIntOS maxDBItem) const;
			virtual Bool TestValid(NN<Data::VariItem> item) const;
			virtual Bool MonthAffected(Int32 year, UInt8 month) const;
			virtual Bool DayAffected(Int32 year, UInt8 month, UInt8 day) const;
		};

		class StringInCondition : public FieldCondition
		{
		private:
			Data::ArrayListStringNN vals;

		public:
			StringInCondition(Text::CStringNZ fieldName, NN<const Data::ArrayListStringNN> val);
			virtual ~StringInCondition();

			virtual ObjectType GetType() const;
			virtual NN<ConditionObject> Clone() const { NN<ConditionObject> cond; NEW_CLASSNN(cond, StringInCondition(this->fieldName->ToCString(), this->vals)); return cond; }
			virtual Bool ToWhereClause(NN<Text::StringBuilderUTF8> sb, DB::SQLType sqlType, Int8 tzQhr, UIntOS maxDBItem) const;
			virtual Bool CanWhereClause(UIntOS maxDBItem) const;
			virtual Bool TestValid(NN<Data::VariItem> item) const;
			virtual Bool MonthAffected(Int32 year, UInt8 month) const;
			virtual Bool DayAffected(Int32 year, UInt8 month, UInt8 day) const;
		};

		class StringNotInCondition : public FieldCondition
		{
		private:
			Data::ArrayListStringNN vals;

		public:
			StringNotInCondition(Text::CStringNZ fieldName, NN<const Data::ArrayListStringNN> val);
			virtual ~StringNotInCondition();

			virtual ObjectType GetType() const;
			virtual NN<ConditionObject> Clone() const { NN<ConditionObject> cond; NEW_CLASSNN(cond, StringNotInCondition(this->fieldName->ToCString(), this->vals)); return cond; }
			virtual Bool ToWhereClause(NN<Text::StringBuilderUTF8> sb, DB::SQLType sqlType, Int8 tzQhr, UIntOS maxDBItem) const;
			virtual Bool CanWhereClause(UIntOS maxDBItem) const;
			virtual Bool TestValid(NN<Data::VariItem> item) const;
			virtual Bool MonthAffected(Int32 year, UInt8 month) const;
			virtual Bool DayAffected(Int32 year, UInt8 month, UInt8 day) const;
		};

		class StringContainsCondition : public FieldCondition
		{
		private:
			NN<Text::String> val;

		public:
			StringContainsCondition(Text::CStringNZ fieldName, Text::CStringNZ val);
			virtual ~StringContainsCondition();

			virtual ObjectType GetType() const;
			virtual NN<ConditionObject> Clone() const { NN<ConditionObject> cond; NEW_CLASSNN(cond, StringContainsCondition(this->fieldName->ToCString(), this->val->ToCString())); return cond; }
			virtual Bool ToWhereClause(NN<Text::StringBuilderUTF8> sb, DB::SQLType sqlType, Int8 tzQhr, UIntOS maxDBItem) const;
			virtual Bool CanWhereClause(UIntOS maxDBItem) const;
			virtual Bool TestValid(NN<Data::VariItem> item) const;
			virtual Bool MonthAffected(Int32 year, UInt8 month) const;
			virtual Bool DayAffected(Int32 year, UInt8 month, UInt8 day) const;
		};

		class StringEqualsCondition : public FieldCondition
		{
		private:
			NN<Text::String> val;

		public:
			StringEqualsCondition(Text::CStringNZ fieldName, Text::CStringNZ val);
			virtual ~StringEqualsCondition();

			virtual ObjectType GetType() const;
			virtual NN<ConditionObject> Clone() const { NN<ConditionObject> cond; NEW_CLASSNN(cond, StringEqualsCondition(this->fieldName->ToCString(), this->val->ToCString())); return cond; }
			virtual Bool ToWhereClause(NN<Text::StringBuilderUTF8> sb, DB::SQLType sqlType, Int8 tzQhr, UIntOS maxDBItem) const;
			virtual Bool CanWhereClause(UIntOS maxDBItem) const;
			virtual Bool TestValid(NN<Data::VariItem> item) const;
			virtual Bool MonthAffected(Int32 year, UInt8 month) const;
			virtual Bool DayAffected(Int32 year, UInt8 month, UInt8 day) const;
		};

		class StringNotEqualsCondition : public FieldCondition
		{
		private:
			NN<Text::String> val;

		public:
			StringNotEqualsCondition(Text::CStringNZ fieldName, Text::CStringNZ val);
			virtual ~StringNotEqualsCondition();

			virtual ObjectType GetType() const;
			virtual NN<ConditionObject> Clone() const { NN<ConditionObject> cond; NEW_CLASSNN(cond, StringNotEqualsCondition(this->fieldName->ToCString(), this->val->ToCString())); return cond; }
			virtual Bool ToWhereClause(NN<Text::StringBuilderUTF8> sb, DB::SQLType sqlType, Int8 tzQhr, UIntOS maxDBItem) const;
			virtual Bool CanWhereClause(UIntOS maxDBItem) const;
			virtual Bool TestValid(NN<Data::VariItem> item) const;
			virtual Bool MonthAffected(Int32 year, UInt8 month) const;
			virtual Bool DayAffected(Int32 year, UInt8 month, UInt8 day) const;
		};

		class StringLikeCondition : public FieldCondition
		{
		private:
			NN<Text::String> val;

		public:
			StringLikeCondition(Text::CStringNZ fieldName, Text::CStringNZ val);
			virtual ~StringLikeCondition();

			virtual ObjectType GetType() const;
			virtual NN<ConditionObject> Clone() const { NN<ConditionObject> cond; NEW_CLASSNN(cond, StringLikeCondition(this->fieldName->ToCString(), this->val->ToCString())); return cond; }
			virtual Bool ToWhereClause(NN<Text::StringBuilderUTF8> sb, DB::SQLType sqlType, Int8 tzQhr, UIntOS maxDBItem) const;
			virtual Bool CanWhereClause(UIntOS maxDBItem) const;
			virtual Bool TestValid(NN<Data::VariItem> item) const;
			virtual Bool MonthAffected(Int32 year, UInt8 month) const;
			virtual Bool DayAffected(Int32 year, UInt8 month, UInt8 day) const;
		};

		class BooleanCondition : public FieldCondition
		{
		private:
			Bool val;

		public:
			BooleanCondition(Text::CStringNZ fieldName, Bool val);
			virtual ~BooleanCondition();

			virtual ObjectType GetType() const;
			virtual NN<ConditionObject> Clone() const { NN<ConditionObject> cond; NEW_CLASSNN(cond, BooleanCondition(this->fieldName->ToCString(), this->val)); return cond; }
			virtual Bool ToWhereClause(NN<Text::StringBuilderUTF8> sb, DB::SQLType sqlType, Int8 tzQhr, UIntOS maxDBItem) const;
			virtual Bool CanWhereClause(UIntOS maxDBItem) const;
			virtual Bool TestValid(NN<Data::VariItem> item) const;
			virtual Bool MonthAffected(Int32 year, UInt8 month) const;
			virtual Bool DayAffected(Int32 year, UInt8 month, UInt8 day) const;
		};

		class NullCondition : public BooleanObject
		{
		private:
			NN<Text::String> fieldName;
			Bool notNull;
		public:
			NullCondition(Text::CStringNZ fieldName, Bool notNull) { this->fieldName = Text::String::New(fieldName); this->notNull = notNull; }
			virtual ~NullCondition() { this->fieldName->Release(); }

			virtual ObjectType GetType() const { return ObjectType::NullCondition; }
			virtual NN<ConditionObject> Clone() const { NN<ConditionObject> cond; NEW_CLASSNN(cond, NullCondition(this->fieldName->ToCString(), this->notNull)); return cond; }
			virtual Bool ToWhereClause(NN<Text::StringBuilderUTF8> sb, DB::SQLType sqlType, Int8 tzQhr, UIntOS maxDBItem) const;
			virtual Bool CanWhereClause(UIntOS maxDBItem) const;
			virtual Bool Eval(NN<Data::VariObject> obj, OutParam<Bool> outVal) const;
			virtual Bool Eval(NN<Data::ObjectGetter> getter, OutParam<Bool> outVal) const;
			virtual Optional<BooleanObject> CreateFieldCondition(Text::CStringNZ fieldName) const;
			virtual void GetFieldList(NN<Data::ArrayListStringNN> fieldList) const;
			virtual Bool HasField(Text::CStringNZ fieldName) const;
			virtual Bool MonthAffected(Int32 year, UInt8 month) const;
			virtual Bool DayAffected(Int32 year, UInt8 month, UInt8 day) const;
		};
	}

	class QueryConditions
	{
	private:
		NN<Conditions::BooleanObject> cond;
		NN<Conditions::BooleanAnd> andCond;
		Optional<Conditions::BooleanOr> orCond;
	public:
		QueryConditions();
		~QueryConditions();

		Bool IsValid(NN<Data::VariObject> obj, OutParam<Bool> outVal);
		Bool IsValid(NN<Data::ObjectGetter> getter, OutParam<Bool> outVal);
		Bool ToWhereClause(NN<Text::StringBuilderUTF8> sb, DB::SQLType sqlType, Int8 tzQhr, UIntOS maxDBItem, NN<Data::ArrayListNN<Conditions::BooleanObject>> clientConditions);
		Bool CanWhereClause(UIntOS maxDBItem) const;
		void GetFieldList(NN<Data::ArrayListStringNN> fieldList) const;
		NN<Conditions::BooleanObject> GetRootCond() const { return cond; }
		NN<QueryConditions> Clone() const;
		Optional<Conditions::BooleanObject> CreateFieldCondition(Text::CStringNZ fieldName) const;

		NN<QueryConditions> TimeBetween(Text::CStringNZ fieldName, const Data::Timestamp &t1, const Data::Timestamp &t2);
		NN<QueryConditions> TimeBefore(Text::CStringNZ fieldName, const Data::Timestamp &val);
		NN<QueryConditions> TimeOnOrBefore(Text::CStringNZ fieldName, const Data::Timestamp &val);
		NN<QueryConditions> TimeOnOrAfter(Text::CStringNZ fieldName, const Data::Timestamp &val);
		NN<QueryConditions> TimeAfter(Text::CStringNZ fieldName, const Data::Timestamp &val);
		NN<QueryConditions> Or();
		NN<QueryConditions> And(NN<Conditions::BooleanObject> innerCond);
		NN<QueryConditions> Int32Equals(Text::CStringNZ fieldName, Int32 val);
		NN<QueryConditions> Int32NotEquals(Text::CStringNZ fieldName, Int32 val);
		NN<QueryConditions> Int32GE(Text::CStringNZ fieldName, Int32 val);
		NN<QueryConditions> Int32LE(Text::CStringNZ fieldName, Int32 val);
		NN<QueryConditions> Int32GT(Text::CStringNZ fieldName, Int32 val);
		NN<QueryConditions> Int32LT(Text::CStringNZ fieldName, Int32 val);
		NN<QueryConditions> Int32In(Text::CStringNZ fieldName, NN<Data::ArrayListNative<Int32>> val);
		NN<QueryConditions> Int32Between(Text::CStringNZ fieldName, Int32 val1, Int32 val2);
		NN<QueryConditions> Int64Equals(Text::CStringNZ fieldName, Int64 val);
		NN<QueryConditions> Int64NotEquals(Text::CStringNZ fieldName, Int64 val);
		NN<QueryConditions> Int64GE(Text::CStringNZ fieldName, Int64 val);
		NN<QueryConditions> Int64LE(Text::CStringNZ fieldName, Int64 val);
		NN<QueryConditions> Int64GT(Text::CStringNZ fieldName, Int64 val);
		NN<QueryConditions> Int64LT(Text::CStringNZ fieldName, Int64 val);
		NN<QueryConditions> Int64Between(Text::CStringNZ fieldName, Int64 val1, Int64 val2);
		NN<QueryConditions> DoubleEquals(Text::CStringNZ fieldName, Double val);
		NN<QueryConditions> DoubleNotEquals(Text::CStringNZ fieldName, Double val);
		NN<QueryConditions> DoubleGE(Text::CStringNZ fieldName, Double val);
		NN<QueryConditions> DoubleLE(Text::CStringNZ fieldName, Double val);
		NN<QueryConditions> DoubleGT(Text::CStringNZ fieldName, Double val);
		NN<QueryConditions> DoubleLT(Text::CStringNZ fieldName, Double val);
		NN<QueryConditions> DoubleBetween(Text::CStringNZ fieldName, Double val1, Double val2);
		NN<QueryConditions> StrIn(Text::CStringNZ fieldName, NN<Data::ArrayListStringNN> vals);
		NN<QueryConditions> StrNotIn(Text::CStringNZ fieldName, NN<Data::ArrayListStringNN> vals);
		NN<QueryConditions> StrContains(Text::CStringNZ fieldName, Text::CStringNZ val);
		NN<QueryConditions> StrEquals(Text::CStringNZ fieldName, Text::CStringNZ val);
		NN<QueryConditions> StrNotEquals(Text::CStringNZ fieldName, Text::CStringNZ val);
		NN<QueryConditions> StrLike(Text::CStringNZ fieldName, Text::CStringNZ val);
		NN<QueryConditions> BoolEquals(Text::CStringNZ fieldName, Bool val);
		NN<QueryConditions> IsNull(Text::CStringNZ fieldName);
		NN<QueryConditions> NotNull(Text::CStringNZ fieldName);

		static NN<QueryConditions> New();
		static Text::CStringZ CompareConditionGetStr(CompareCondition cond);
		static Bool ObjectValid(NN<Data::VariObject> obj, NN<Data::ArrayListNN<Conditions::BooleanObject>> conditionList, OutParam<Bool> outVal);
		static Bool ObjectValid(NN<Data::ObjectGetter> getter, NN<Data::ArrayListNN<Conditions::BooleanObject>> conditionList, OutParam<Bool> outVal);
		static Optional<QueryConditions> ParseStr(Text::CStringNZ s, DB::SQLType sqlType, Int8 tzQhr);
	private:
		static NN<Conditions::TimeObject> TSField(Text::CStringNZ fieldName);
		static NN<Conditions::NumberObject> NumField(Text::CStringNZ fieldName);
		static NN<Conditions::TimeObject> TimeObj(const Data::Timestamp& val);
		static NN<Conditions::NumberObject> Int32Obj(Int32 val);
		static NN<Conditions::NumberObject> Int64Obj(Int64 val);
		static NN<Conditions::NumberObject> DoubleObj(Double val);
	};
}
#endif
