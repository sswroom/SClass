#ifndef _SM_NET_ASN1NAMES
#define _SM_NET_ASN1NAMES
#include "Data/ArrayListNative.hpp"
#include "Data/ArrayListNN.hpp"
#include "Net/ASN1Util.h"
#include "Text/StringBuilderUTF8.h"

namespace Net
{
	class ASN1Names
	{
	private:
		typedef void (CALLBACKFUNC ContentFunc)(NN<ASN1Names> names);

		enum class RuleCond
		{
			Any,
			TypeIsItemType,
			TypeIsTime,
			TypeIsString,
			TypeIsOpt,
			RepeatIfTypeIs,
			LastOIDAndTypeIs,
			AllNotMatch
		};

		struct RuleContainer;
		struct NameRule
		{
			RuleCond cond;
			Net::ASN1Util::ItemType itemType;
			Text::CString condParam;
			Text::CStringZ name;
			ContentFunc contentFunc;
			UnsafeArrayOpt<Text::CStringZ> enumVals;
			UIntOS enumCnt;
		};

		struct RuleContainer
		{
			Data::ArrayListNN<NameRule> rules;
			Optional<RuleContainer> parent;
		};

		RuleCond currCond;
		Net::ASN1Util::ItemType currItemType;
		Text::CString currCondParam;
		Data::ArrayListNN<NameRule> rules;

		Data::ArrayListNative<UIntOS> readLev;
		UIntOS readIndex;
		Optional<RuleContainer> readContainer;
		UInt8 readLastOID[32];
		UIntOS readLastOIDLen;
	private:
		void AddRule(NN<NameRule> rule);
		void FreeContainer(NN<RuleContainer> container);
		void ClearRules(NN<Data::ArrayListNN<NameRule>> rules);

	public:
		ASN1Names();
		~ASN1Names();

		void ReadBegin();
		Text::CStringZ ReadName(Net::ASN1Util::ItemType itemType, UIntOS len, UnsafeArray<const UInt8> buff);
		Text::CString ReadNameNoDef(Net::ASN1Util::ItemType itemType, UIntOS len, UnsafeArray<const UInt8> buff);
		void ReadContainerBegin();
		void ReadContainerEnd();

		NN<ASN1Names> AnyCond();
		NN<ASN1Names> TypeIs(Net::ASN1Util::ItemType itemType);
		NN<ASN1Names> TypeIsTime();
		NN<ASN1Names> TypeIsString();
		NN<ASN1Names> TypeIsOpt(UInt8 index);
		NN<ASN1Names> RepeatIfTypeIs(Net::ASN1Util::ItemType itemType);
		NN<ASN1Names> LastOIDAndTypeIs(Text::CStringZ oidText, Net::ASN1Util::ItemType itemType);
		NN<ASN1Names> AllNotMatch();

		NN<ASN1Names> Container(Text::CStringZ name, ContentFunc func);
		NN<ASN1Names> NextValue(Text::CStringZ name);
		NN<ASN1Names> Enum(Text::CStringZ name, UnsafeArray<Text::CStringZ> enumVals, UIntOS enumCnt);

		NN<ASN1Names> SetCertificate(); //PKIX1Explicit88
		NN<ASN1Names> SetRSAPublicKey(); //PKCS-1
		NN<ASN1Names> SetRSAPrivateKey(); //PKCS-1
		NN<ASN1Names> SetPKCS7ContentInfo(); //PKCS-7
		NN<ASN1Names> SetEncryptedPrivateKey(); //PKCS-8
		NN<ASN1Names> SetCertificationRequest(); //PKCS-10
		NN<ASN1Names> SetCertificationList(); //RFC5280
		NN<ASN1Names> SetPFX(); //PKCS-12
	};
}
#endif
