#pragma once

// Shared map table. The menu and the level builders use these names, tags and
// blurbs, so there is only one copy of each.
enum MapId { MAP_BACKROOMS = 0, MAP_POOL = 1, MAP_NEIGHBORHOOD = 2, MAP_COUNT = 3, MAP_PLAYABLE_COUNT = 1 };

struct MapInfo {
    const char* name;
    const char* tag;
    const char* blurb;
};

inline const MapInfo MAP_INFO[MAP_COUNT] = {
    {"THE BACKROOMS", "01 / THE COMPLEX",
     "YELLOW CARPET, LONG SIGHTLINES, DEAD-END ROOMS AND FLUORESCENT HUM."},
    {"THE POOLROOMS", "02 / SUBMERGED WING",
     "PALE TILED HALLS, REFLECTIVE WATER, A SUNKEN BASIN AND DISTANT ECHOES."},
    {"THE NEIGHBORHOOD", "03 / STREET LEVEL",
     "STREETS, HOUSES AND PARKED CARS AT TRUE SCALE. PORCH LIGHTS, EMPTY LAWNS."},
};
