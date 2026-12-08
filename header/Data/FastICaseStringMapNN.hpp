#ifndef _SM_DATA_FASTICASESTRINGMAPNN
#define _SM_DATA_FASTICASESTRINGMAPNN
#include "Data/FastStringMapNN.hpp"

namespace Data
{
	template <class T> class FastICaseStringMapNN : public FastStringMapNN<T, true>
	{
	public:
		FastICaseStringMapNN() : FastStringMapNN<T, true>() {}
		FastICaseStringMapNN(NN<const FastICaseStringMapNN<T>> map) : FastStringMapNN<T, true>(NN<const FastStringMapNN<T, true>>::ConvertFrom(map)) {}
		FastICaseStringMapNN(const FastICaseStringMapNN<T> &map) : FastStringMapNN<T, true>(NN<const FastStringMapNN<T, true>>(map)) {}
		FastICaseStringMapNN<T> &operator=(const FastICaseStringMapNN<T> &map) = delete;
	};
}
#endif
