#pragma once

#include <functional>

#include "Timestamp.h"

namespace mymuduo {
    namespace Callbacks {

using EventCallback = std::function<void()>;
using ReadEventCallback = std::function<void(Timestamp)>;


    }
}

