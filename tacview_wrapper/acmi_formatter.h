#pragma once

#include "shared_memory_protocol.h"
#include <string>
#include <sstream>

namespace tactical {

class ACMIFormatter {
public:
    static std::string formatHeader(const SharedMemoryData& data);
    static std::string formatTimeFrame(double time_seconds);
    static std::string formatAircraft(const AircraftState& aircraft);
    static std::string formatMissile(const MissileState& missile);
    static std::string formatEvent(const Event& event);
    static std::string formatRemoveObject(uint32_t object_id);

    static std::string escapeText(const std::string& text);
    static std::string getAircraftType(AircraftType type);
    static std::string getCoalition(Coalition coalition);

private:
    static std::string formatPosition(const Vector3D& pos, const Orientation& orient);
};

} // namespace tactical
