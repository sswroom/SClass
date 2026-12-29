#ifndef _SM_MANAGE_ENVIRONMENTVAR
#define _SM_MANAGE_ENVIRONMENTVAR
#include "Data/ICaseStringMapObj.hpp"

namespace Manage
{
	class EnvironmentVar
	{
	private:
		void *envs;
		Data::ICaseStringMapObj<UnsafeArrayOpt<const UTF8Char>> names;
	public:
		EnvironmentVar();
		~EnvironmentVar();

		UnsafeArrayOpt<const UTF8Char> GetValue(Text::CStringZ name);
		void SetValue(Text::CStringZ name, Text::CStringZ val);

		static UnsafeArrayOpt<UTF8Char> GetEnvValue(UnsafeArray<UTF8Char> buff, Text::CStringZ name);
	};
}
#endif
