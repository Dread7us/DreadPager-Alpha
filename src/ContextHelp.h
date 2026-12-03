// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stddef.h>
namespace dreadhelp {
enum class Section {Settings,Tools,Satellites,Gallery,WiFi,Observer,Alerts};
inline constexpr const char *settings[]={
 "Mute scheduled alerts; previews still work", "Warn before the battery gets too low",
 "Choose which way the thumbwheel moves", "Keyboard light always follows the screen",
 "Battery sleeps; USB standby stays reachable", "Restart, power off, or just darken screen",
 "Open battery, files, clock, and help", "Adjust display brightness with the wheel",
 "Vibrate when a survey completes", "Blank the display after inactivity",
 "Quiet tips follow your selected control", "Choose units, local date, time, and zone", "Return to the module list"};
inline constexpr const char *tools[]={
 "See voltage, capacity, and charging state", "Check the detected hardware and memory",
 "See active tasks; press to stop them", "Save survey results to your microSD",
 "Browse files without formatting the card", "Share app files through a private hotspot",
 "Review recent survey counts", "Edit local time or sync a fresh GPS fix",
 "Read controls and step-by-step workflows", "Measure battery use with tasks stopped",
 "ISS passes, alerts, and internet imagery", "Name devices and compare signal strength", "Return to the previous screen"};
inline constexpr const char *satellites[]={
 "Predicted ISS path; this is not radio RX", "Uses your time zone; location is needed",
 "Cached pictures open without Wi-Fi", "Fetch recent ISS orbit data on demand",
 "Choose warning time and vibration style", "Use GPS or enter your own coordinates",
 "Join 2.4GHz Wi-Fi for internet updates", "Inspect data age and update status",
 "Read what each satellite feature needs", "Return without changing your settings"};
inline constexpr const char *gallery[]={
 "NOAA western hemisphere; press to view", "NOAA eastern hemisphere; press to view",
 "NASA daily composite; check its date", "Regional view needs an observer location",
 "Get a fresh copy; keep the old cache", "Return to the Satellites menu"};
inline constexpr const char *wifi[]={
 "Scan 2.4GHz; choose your network", "Wheel offers Show password; starts hidden",
 "Test sign-in and IP; radio turns off after", "Used only when no app profile is saved",
 "Remove this app's saved Wi-Fi profile", "Return; saved credentials stay on device"};
inline constexpr const char *observer[]={
 "Wait for a fresh GPS position fix", "Enter coordinates; altitude uses Settings",
 "Remove location and regional image cache", "Return to the Satellites menu"};
inline constexpr const char *alerts[]={
 "Choose how early a pass warning arrives", "Higher elevation filters low passes",
 "Set the strength of hardware effects", "Choose single, double, triple, or buzz",
 "Mute scheduled vibration without erasing it", "Preview works even with warnings off",
 "Return; changes are already saved"};
struct Catalog {const char *const *items;size_t size;};
template<size_t N> constexpr Catalog entries(const char *const (&items)[N]){return {items,N};}
constexpr Catalog catalog(Section s){switch(s){
 case Section::Settings:return entries(settings);case Section::Tools:return entries(tools);
 case Section::Satellites:return entries(satellites);case Section::Gallery:return entries(gallery);
 case Section::WiFi:return entries(wifi);case Section::Observer:return entries(observer);
 case Section::Alerts:return entries(alerts);
 }return {nullptr,0};}
inline const char *hint(Section s,int row){auto c=catalog(s);return row>=0&&size_t(row)<c.size?c.items[row]:"Wheel selects / press opens / Back returns";}
}
