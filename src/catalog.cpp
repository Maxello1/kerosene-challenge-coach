#include "catalog.hpp"

namespace cc {
// Numeric targets use whole dollars, seconds and metres rounded up from miles.
// Requirements are also visible in GTA's Progress menu. See README for sources.
const Entry catalog[] = {
    // Combat
    {"Speed Kills", "Kill 3 enemies in under 30 seconds. First kill starts the clock. Log any missed kills.", 3, tally, 30, alive},
    {"Melee Combat", "Chain 5 melee weapon kills or knockouts. Reset on a broken streak.", 5, tally, 0, alive},
    {"Explosive Combat", "Count 3 enemies hurt by the same explosion. Reset for each blast.", 3, tally, 0, series},
    {"Headshots", "Land 4 lethal headshots in one combat focus. Reset between uses.", 4, tally, 0, alive},
    {"Drive-Bys", "Log 5 drive-by kills within 60 seconds. Stay in the same vehicle.", 5, tally, 60, alive | driver},
    {"Stealth Sniping", "Snipe 7 unaware enemies through a scope. Death or arrest ends the run.", 7, tally, 0, alive},
    {"Incendiary", "Damage 5 enemies with fire in less than 15 seconds.", 5, tally, 15, alive},
    {"Revolver Headshots", "Kill 6 with revolver headshots. Reset on a reload or weapon swap.", 6, tally, 0, alive},
    {"Long-Range Sniping", "Get 3 scoped sniper kills from at least 91.5 m in under 10 seconds.", 3, tally, 10, alive},
    {"High Explosive", "Hurt 8 enemies with explosives in under 20 seconds. Take no damage.", 8, tally, 20, alive | noDamage},
    // Criminal
    {"Mugging", "Rob 5 pedestrians. Log one per victim.", 5},
    {"Stick Ups", "Rob 3 stores today. Avoid death and arrest.", 3, tally, 0, alive | daily},
    {"Carjacking", "Carjack 3 vehicles and deliver each to Pay 'n' Spray today. Stay alive and free.", 3, tally, 0, alive | daily},
    {"Mugging Spree", "Steal $500 cash from pedestrians today. Avoid death and arrest.", 500, cash, 0, daily | alive},
    {"Cop Car Theft", "In a stolen police vehicle, start a run while wanted. Keep stars for 5 minutes in that vehicle.", 300, chase, 0, alive | driver | startFirst},
    {"Cop Weapon Theft", "Take a gun from each of 5 different police trunks. Avoid death and arrest.", 5, tally, 0, alive},
    {"Stick Up Spree", "Rob 2 stores per county across 5 counties in under 20 minutes. Stay alive and free.", 10, tally, 1200, alive},
    {"Cop Tow", "Start while towing an occupied police vehicle. Keep moving for 1 mile, then confirm the tow.", 1, measuredRun, 0, driver | startFirst},
    {"Carjacking Spree", "Register or respray stolen vehicles from 10 makes at Pay 'n' Spray in under 30 minutes. Stay alive and free.", 10, tally, 1800, alive},
    {"Carjacking Pro", "Make $100,000 selling stolen vehicles at fences or Pay 'n' Spray today. Stay alive and free.", 100000, cash, 0, daily | alive},
    // Exploration
    {"WAiNK Locations", "Scan 4 distinct curiosities, landmarks or sculptures in WAiNK.", 4},
    {"Skyscrapers", "Reach the top of each of the 5 tallest towers in Vice-Dale County.", 5},
    {"Collectible Cards", "Find 3 collectible cards per county. Log each county once all 3 are found.", 5},
    {"Encyclopedia", "Discover 100 entries across vehicles, weapons and animals.", 100},
    {"Underwater Discoveries", "Explore 25 distinct unusual sights on the seabed.", 25},
    {"Rail Tour", "Ride the train for 1 mile without skipping in each county today. Log each county once.", 5, tally, 0, daily},
    {"Underwater Treasures", "Recover 85 underwater treasures.", 85},
    {"Black Hole Wrecks", "Find all 11 Black Hole wrecks.", 11},
    {"Road Trip", "Drive through all 14 towns and cities today. Stay in the vehicle and use pump service for fuel.", 14, tally, 0, daily | driver},
    {"Helipad Flyovers", "Pass within 30.5 m above each of 41 Vice City and Vice Beach helipads in under 10 minutes.", 41, tally, 600, alive},
    // Fitness
    {"Gym Member", "Join a gym and confirm your membership.", 1},
    {"Foot Travel", "Cover 5 miles on foot in one game day. Coach estimates horizontal distance.", 8047, metres, 0, daily},
    {"Pro Cyclist", "Cycle 15 miles in one game day. Ride a bicycle to start measuring.", 24141, metres, 0, daily},
    {"Pro Swimmer", "Swim 3 miles in one game day. Coach measures horizontal swimming distance.", 4829, metres, 0, daily},
    {"Balanced Workout", "Complete all 19 gym exercises today, including the tire flip, EZ bar and cardio equipment.", 19, tally, 0, daily},
    {"Strength Regime", "Keep both characters at Strength 4 for 5 consecutive days. Log one per day. Reset on a drop.", 5},
    {"Cardio Regime", "Keep both characters at Cardio 4 for 5 consecutive days. Log one per day. Reset on a drop.", 5},
    {"Waning Sands Run", "Start at the Tip pier gate. Reach Waning Sands on foot in under 13 minutes without damage.", 1, tally, 780, startFirst | alive | noDamage},
    {"Tequesta Swim", "Start at Tequest Retreat. Swim to Starfish Island in less than 15 minutes.", 1, tally, 900, startFirst | alive},
    {"Southwind Cycle", "Start at Williams Guest House, Grayson. Cycle to Chicky's Tiki Bar, Southwind in under 22 minutes without falling.", 1, tally, 1320, startFirst | driver},
    // Shopping
    {"Vehicle Modder", "Have a mod shop fit 5 modifications to your vehicle.", 5},
    {"Grocery Shopper", "Spend more than $250 at convenience or liquor stores today.", 251, cash, 0, daily},
    {"Well Armed", "Buy 3 sidearms and 3 longarms at Ammu-Nation. Count sidearms first.", 6},
    {"Well Groomed", "Spend more than $1,000 at barbers, hairdressers or salons.", 1001, cash},
    {"Stylishly Armed", "Get Ammu-Nation cosmetics for 5 sidearms and 5 longarms. Count sidearms first.", 10},
    {"Well Dressed", "Spend more than $5,000 on clothing.", 5001, cash},
    {"Custom Ride", "Spend more than $20,000 in one mod shop visit. Reset when leaving.", 20001, cash, 0, series},
    {"Heavily Armed", "Spend more than $50,000 at Ammu-Nation.", 50001, cash},
    {"Serious Modder", "Spend more than $125,000 at mod shops.", 125001, cash},
    {"Nest Egg", "Reach $1,500,000 in BuckMe checking. Coach reads the checking balance while pinned.", 1500000, bank},
    // Sports
    {"Basketball Rookie", "Make a basket at 3 different hoops today.", 3, tally, 0, daily},
    {"Golf Rookie", "Start before teeing off. Play 18 holes at King Gator or Frontier in under 30 minutes. Finish at -3 or better.", 18, tally, 1800, startFirst},
    {"Basketball Streak", "Make 10 shots in a row in under 2 minutes. Reset on a miss.", 10, tally, 120, series},
    {"Pool Streak", "Win at 3 pool venues today. Reset if you quit or lose.", 3, tally, 0, daily | series},
    {"Basketball Tour", "Score a basket in each of the 5 counties.", 5},
    {"Golf Pro", "Finish 18 holes at par or better at King Gator and Frontier today. Log each course.", 2, tally, 0, daily},
    {"Triple Bank", "Pot a ball after banking the cue ball off 3 rails on one shot.", 1},
    {"Basketball Pro", "Make a basket at each of Leonida's 100 hoops.", 100},
    {"8-Ball Break", "Win by potting the 8-ball on your break.", 1},
    {"Double Hole In One", "Ace 2 consecutive holes in one game at King Gator or Frontier. Reset on a miss.", 2, tally, 0, series},
    // Survival
    {"Alligator Kills", "Kill 3 wild alligators.", 3},
    {"Big Fish", "Land a fish weighing at least 20 lb.", 1},
    {"Marksman", "Earn a medal at each shooting range today. Count each range once.", 2, tally, 0, daily},
    {"Catch of the Day", "Catch 3 fish on each of 4 lures today. Log each lure once it has 3 catches.", 4, tally, 0, daily},
    {"Zoologist", "Study 20 distinct animal species.", 20},
    {"Angler", "Catch 4 different fish species in under 6 minutes.", 4, tally, 360},
    {"Pro Marksman", "Earn 3 straight Master golds on distinct range events. Reset on failure or quit.", 3, tally, 0, series},
    {"Hunting Spree", "Kill a boar, rattlesnake and panther in under 15 minutes. Avoid enemy and animal damage.", 3, tally, 900, alive | noDamage},
    {"Pro Angler", "Catch all 35 fish species. Log each species once.", 35},
    {"Legendary Hunter", "Hunt all 8 unique animals.", 8},
    // Vehicle
    {"Vehicle Discovery", "Examine or discover 6 different vehicles.", 6},
    {"Wheelie", "Start as you lift the front wheel. Hold one wheelie for 403 m, then confirm. Reset if it drops.", 1, measuredRun, 0, driver | startFirst},
    {"Winning Streak", "Win a race with each class. Muscle, sports and supercar.", 3},
    {"Throttled", "Drive a motor vehicle above 100 mph for 2 miles without dropping to the limit.", 3219, fastDistance, 0, driver},
    {"Drawbridge Jump", "Clear a drawbridge by over 100 ft 3 times without exiting. Confirm each measured landing.", 3, bridgeJump, 0, driver},
    {"Top Speed", "Reach 175 mph in a car, truck or motorcycle. Coach shows peak mph. Confirm the vehicle.", 175, speed},
    {"Train Landing", "Land a plane on a moving train and keep it intact.", 1},
    {"Oceanarium Jump", "Bail out at 0.5 mile or higher. Parachute safely into the orca or dolphin tank at Vice City Oceanarium.", 1},
    {"Rally Winner", "Win at Thrillbilly, Gellhorn and Boone in succession today. Reset on loss, quit or restart.", 3, tally, 0, daily | series},
    {"Train Jump", "Land 2 motorcycle jumps of at least 75 ft on a moving train within 20 minutes.", 2, tally, 1200, alive},

    // Player and weapon unlocks
    {"$250,000", "Earn $250,000 from goods sold to fences.", 250000, cash},
    {"Body Armor", "Finish 100 workouts.", 100},
    {"Drunk", "Spend $2,500 on alcoholic drinks.", 2500, cash},
    {"No Fall Damage", "Survive 20 falls from at least 12 m.", 20},
    {"Parachute", "Make 50 jumps from a height of at least 91.5 m.", 50},
    {"Raise Heat Level", "Escape exactly 3 stars 25 times. Stay clear for 3 seconds.", 25, clears},
    {"Raise Wanted Level", "Escape exactly 3 stars 50 times. Stay clear for 3 seconds.", 50, clears},
    {"Unlimited Focus", "Kill 100 enemies with headshots.", 100},
    {"All Explosive Weapons", "Throw 100 grenades.", 100},
    {"Attack Force", "Defeat 100 enemies in melee combat.", 100},
    {"Exploding Balls", "Damage 20 enemies with explosives.", 20},
    {"Exploding Bottles", "Throw 100 Molotov cocktails.", 100},
    {"Explosive Shotgun", "Damage 100 enemies with explosives.", 100},
    {"Hauners H-AT", "Destroy 100 vehicles.", 100},
    {"Incendiary Ammo", "Inflict fire damage on 100 enemies.", 100},
    {"Infinite Ammo", "Earn 25 silver or gold medals on the range.", 25},
    {"Max Ammo", "Earn 25 range medals of bronze or higher.", 25},
    {"No Reload", "Earn 25 gold medals at shooting ranges.", 25},
    {"Vehicle Force", "Kill 25 enemies with a vehicle.", 25},
    {"Repair Vehicle", "Earn 10 race wins across the three racing venues.", 10},
    {"Unlimited Nitrous", "Land 50 stunt jumps.", 50},
    // Category rewards are calculated from the story log.
    {"Bravado Banshee", "Complete Combat.", 10, category, 0, 0, 0},
    {"'65 Vapid Dominator", "Complete Fitness.", 10, category, 0, 0, 3},
    {"Progen Emerus", "Complete Vehicle.", 10, category, 0, 0, 7},
    {"Truffade Thrax", "Complete Shopping.", 10, category, 0, 0, 4},
    {"Vapid Stanier G2 Taxi", "Complete 5 Sports goals.", 5, category, 0, 0, 5},
    {"Brimstone Golfer", "Complete Sports.", 10, category, 0, 0, 5},
    {"Maibatsu Boomazoom", "Complete 5 Shopping goals.", 5, category, 0, 0, 4},
    {"Nagasaki Carbon RS", "Complete Exploration.", 10, category, 0, 0, 2},
    {"Maibatsu Sanchez", "Complete 5 Criminal goals.", 5, category, 0, 0, 1},
    {"Tuff BMX", "Complete 5 Fitness goals.", 5, category, 0, 0, 3},
    {"Western Zombie Bobber", "Complete Criminal.", 10, category, 0, 0, 1},
    {"HVY Bulldozer", "Discover the bulldozer in the vehicle collection.", 1},
    {"Hauners Rhino Tank", "Complete Survival.", 10, category, 0, 0, 6},
    {"Interstate Ambulance", "Discover the ambulance in the vehicle collection.", 1},
    {"MTL Pumper", "Discover the Pumper in the vehicle collection.", 1},
    {"Airboat 09", "Complete 5 Survival goals.", 5, category, 0, 0, 6},
    {"Hauners P-996 LAZER", "Finish all 80 story challenges.", 80, category, 0, 0, 8},
    {"Inflatable Flamingo", "Destroy 50 cocaine flamingos.", 50},
    {"Lapwing Mallard", "Complete 5 Vehicle goals.", 5, category, 0, 0, 7},
    {"Nagasaki Sea Sparrow", "Complete 5 Exploration goals.", 5, category, 0, 0, 2},
    {"Speeder 700 GT", "Complete 5 Combat goals.", 5, category, 0, 0, 0},
    {"Cycle Weather", "Reveal the entire map. Confirm in GTA.", 1},
    {"Move Time Forward", "Collect 10 watches.", 10},
    {"Pause Time of Day", "Collect 20 watches.", 20},
    {"Bubblegum", "Collect all 24 Flamingos cards.", 24},
    {"Cataclysm", "Discover Martha's Vamos.", 1},
    {"Dark Mirror", "Make $500,000 selling vehicles.", 500000, cash},
    {"Dollhouse", "Spend 8 hours with your partner. Use Start to time minutes together. Press again to pause.", 480, minutes},
    {"Faded Glory", "Rob 50 stores with your partner.", 50},
    {"Fast Forward", "Meditate 50 times.", 50},
    {"Fisheye", "Catch 100 fish.", 100},
    {"Golden Hour", "Hold hands for 4 hours in total. Use Start to time it. Press again to pause.", 240, minutes},
    {"Hellscape", "Steal 100 police vehicles.", 100},
    {"Migraine", "Stay alive and wanted at 6 stars for 6 minutes.", 360, wantedTime},
    {"Neon Jungle", "Discover all 16 Girlypop vehicles.", 16},
    {"Pinhole", "Clear 25 gang operations with your partner.", 25},
    {"Pixel Art", "Make $250,000 selling collectibles.", 250000, cash},
    {"Powdered Sugar", "Scan all 3 C0-B8 spacecraft fragments in WAiNK.", 3},
    {"Videotape", "Finish 50 activities with your partner.", 50},
    {"Yesteryear", "Discover the Ridgway.", 1},
    {"Super Jump", "Jump at least 15 m over a drawbridge in a vehicle 50 times. Confirm measured landings.", 50, bridgeJump}
};
static_assert(std::size(catalog) == entryCount);
unsigned groupOf(unsigned id) {
    for (unsigned g = 0; g < std::size(groups); ++g)
        if (id >= groups[g].start && id < groups[g].start + groups[g].size) return g;
    return 0;
}
const char* method(unsigned id) {
    const auto& e = catalog[id];
    switch (id) {
    case speedKills: case meleeCombat: case driveBys: case focusKills: case meleeKills:
    case vehicleKills: case gators: case grenades: case molotovs: return "Auto + log";
    case ambulance: case pumper: case ridgway: case bulldozer: return "Drive or log";
    }
    switch (e.rule) {
    case category: return "Story totals";
    case wantedTime: case clears: case bank: return "Automatic";
    case metres: return "Automatic";
    case chase: return "Car + Start";
    case speed: case bridgeJump: case measuredRun: return "Read + confirm";
    case fastDistance: return "Speed + distance";
    case minutes: return "Manual timer";
    default: return e.seconds ? "Timed log" : e.flags & daily ? "Daily log" : "Manual log";
    }
}
} // namespace cc
