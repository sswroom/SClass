#ifndef _SM_NET_SAMLSTATUSCODE
#define _SM_NET_SAMLSTATUSCODE
#include "Text/CString.h"

namespace Net
{
	enum class SAMLStatusCode
	{
		Unknown,
		Success,
		Requester,
		Responder,
		VersionMismatch,
		AuthnFailed,
		InvalidAttrNameOrValue,
		InvalidNameIDPolicy,
		NoAuthnContext,
		NoAvailableIDP,
		NoPassive,
		NoSupportedIDP,
		PartialLogout,
		ProxyCountExceeded,
		RequestDenied,
		RequestUnsupported,
		RequestVersionDeprecated,
		RequestVersionTooHigh,
		RequestVersionTooLow,
		ResourceNotRecognized,
		TooManyResponses,
		UnknownAttrProfile,
		UnknownPrincipal,
		UnsupportedBinding
	};

	Text::CStringZ SAMLStatusCodeGetName(SAMLStatusCode statusCode);
	Text::CStringZ SAMLStatusCodeGetString(SAMLStatusCode statusCode);
	SAMLStatusCode SAMLStatusCodeFromString(Text::CStringNZ statusCode);
}
#endif
