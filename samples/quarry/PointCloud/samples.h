// Made-up scans to try things on: points over a surface, with a scanner's noise and a
// few stray points.
#pragma once

#include "cloud.h"

#include <QStringList>

namespace Samples {
QStringList names();
Cloud make(int which);
}
