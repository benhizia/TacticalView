#include "acmi_formatter.h"
#include <iomanip>
#include <ctime>
#include <sstream>

namespace tactical {

std::string ACMIFormatter::formatHeader(const SharedMemoryData& data) {
    std::ostringstream oss;

    // File type and version
    oss << "FileType=text/acmi/tacview\n";
    oss << "FileVersion=2.2\n";

    // Get current time for reference
    auto now = std::time(nullptr);
    std::tm tm_utc;
#ifdef _WIN32
    gmtime_s(&tm_utc, &now);
#else
    gmtime_r(&now, &tm_utc);
#endif

    char time_buffer[64];
    std::strftime(time_buffer, sizeof(time_buffer), "%Y-%m-%dT%H:%M:%SZ", &tm_utc);

    // Global properties (object ID 0)
    oss << "0,ReferenceTime=" << time_buffer << "\n";
    oss << "0,Author=TacticalView Simulator\n";
    oss << "0,Title=Real-Time Flight Simulation\n";
    oss << "0,Category=Simulation\n";
    oss << "0,ReferenceLongitude=" << std::fixed << std::setprecision(6)
        << data.reference_longitude << "\n";
    oss << "0,ReferenceLatitude=" << std::fixed << std::setprecision(6)
        << data.reference_latitude << "\n";

    return oss.str();
}

std::string ACMIFormatter::formatTimeFrame(double time_seconds) {
    std::ostringstream oss;
    oss << "#" << std::fixed << std::setprecision(2) << time_seconds << "\n";
    return oss.str();
}

std::string ACMIFormatter::formatAircraft(const AircraftState& aircraft) {
    std::ostringstream oss;

    // Object ID and transform
    oss << std::hex << aircraft.id << std::dec << ","
        << formatPosition(aircraft.position, aircraft.orientation);

    // Name and type
    oss << ",Name=" << escapeText(aircraft.name);
    oss << ",CallSign=" << escapeText(aircraft.callsign);
    oss << ",Type=Air+FixedWing+" << getAircraftType(aircraft.type);

    // Coalition and color
    oss << ",Coalition=" << getCoalition(aircraft.coalition);

    if (aircraft.coalition == Coalition::ALLIES) {
        oss << ",Color=Blue";
    } else if (aircraft.coalition == Coalition::ENEMIES) {
        oss << ",Color=Red";
    }

    // Flight parameters
    oss << std::fixed << std::setprecision(2);
    oss << ",IAS=" << aircraft.ias;
    oss << ",TAS=" << aircraft.tas;
    oss << ",Mach=" << aircraft.mach;
    oss << ",AOA=" << aircraft.aoa;
    oss << ",Throttle=" << aircraft.throttle;
    oss << ",FuelWeight=" << aircraft.fuel;

    // Flags
    if (aircraft.afterburner) oss << ",Afterburner=1";
    if (aircraft.landing_gear) oss << ",LandingGear=1";
    if (aircraft.airbrakes) oss << ",AirBrakes=1";

    // Radar data
    if (aircraft.radar.active) {
        oss << ",RadarMode=1";
        oss << ",RadarAzimuth=" << aircraft.radar.azimuth;
        oss << ",RadarElevation=" << aircraft.radar.elevation;
        oss << ",RadarRange=" << aircraft.radar.range;
        oss << ",RadarHorizontalBeamwidth=" << aircraft.radar.horizontal_beamwidth;
        oss << ",RadarVerticalBeamwidth=" << aircraft.radar.vertical_beamwidth;

        if (aircraft.radar.locked_target_id != 0) {
            oss << ",LockedTarget=" << std::hex << aircraft.radar.locked_target_id << std::dec;
        }
    }

    oss << "\n";
    return oss.str();
}

std::string ACMIFormatter::formatMissile(const MissileState& missile) {
    std::ostringstream oss;

    // Object ID and transform
    oss << std::hex << missile.id << std::dec << ","
        << formatPosition(missile.position, missile.orientation);

    // Name and type
    oss << ",Name=" << escapeText(missile.name);
    oss << ",Type=Weapon+Missile";

    // Parent (source aircraft)
    oss << ",Parent=" << std::hex << missile.source_aircraft_id << std::dec;

    // Flight parameters
    oss << std::fixed << std::setprecision(2);
    oss << ",Mach=" << missile.mach;

    if (missile.locked_target_id != 0) {
        oss << ",LockedTarget=" << std::hex << missile.target_aircraft_id << std::dec;
    }

    oss << "\n";
    return oss.str();
}

std::string ACMIFormatter::formatEvent(const Event& event) {
    std::ostringstream oss;

    std::string event_type;
    switch (event.type) {
        case EventType::MISSILE_FIRED:
            // Format: Event=Message|source_id|target_id|text
            oss << "0,Event=Message|" << std::hex << event.object_id_1 << "|"
                << event.object_id_2 << std::dec << "|" << escapeText(event.message) << "\n";
            break;

        case EventType::MISSILE_HIT:
            oss << "0,Event=Destroyed|" << std::hex << event.object_id_2 << std::dec << "\n";
            break;

        case EventType::AIRCRAFT_DESTROYED:
            oss << "0,Event=Destroyed|" << std::hex << event.object_id_1 << std::dec << "\n";
            break;

        case EventType::TAKEOFF:
            oss << "0,Event=TakenOff|" << std::hex << event.object_id_1 << std::dec << "\n";
            break;

        case EventType::LANDING:
            oss << "0,Event=Landed|" << std::hex << event.object_id_1 << std::dec << "\n";
            break;

        default:
            // Generic message event
            if (event.message[0] != '\0') {
                oss << "0,Event=Message|" << escapeText(event.message) << "\n";
            }
            break;
    }

    return oss.str();
}

std::string ACMIFormatter::formatRemoveObject(uint32_t object_id) {
    std::ostringstream oss;
    oss << "-" << std::hex << object_id << std::dec << "\n";
    return oss.str();
}

std::string ACMIFormatter::formatPosition(const Vector3D& pos, const Orientation& orient) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(6);
    oss << "T=" << pos.x << "|" << pos.y << "|" << std::setprecision(2) << pos.z;

    // Add orientation (roll, pitch, yaw)
    oss << "|" << std::setprecision(2) << orient.roll
        << "|" << orient.pitch
        << "|" << orient.yaw;

    return oss.str();
}

std::string ACMIFormatter::escapeText(const std::string& text) {
    std::string result;
    result.reserve(text.size());

    for (char c : text) {
        if (c == ',') {
            result += "\\,";
        } else if (c == '\n' || c == '\r') {
            // Skip newlines
        } else {
            result += c;
        }
    }

    return result;
}

std::string ACMIFormatter::getAircraftType(AircraftType type) {
    switch (type) {
        case AircraftType::FIGHTER: return "Fighter";
        case AircraftType::BOMBER: return "Bomber";
        case AircraftType::TRANSPORT: return "Transport";
        case AircraftType::HELICOPTER: return "Helicopter";
        case AircraftType::UAV: return "Drone";
        default: return "Unknown";
    }
}

std::string ACMIFormatter::getCoalition(Coalition coalition) {
    switch (coalition) {
        case Coalition::ALLIES: return "Allies";
        case Coalition::ENEMIES: return "Enemies";
        case Coalition::NEUTRAL: return "Neutral";
        default: return "Neutral";
    }
}

} // namespace tactical
