#pragma once
namespace jj::overdrive {
// Component-derived feedback network. Retain the plugins' existing quadratic
// effective knob taper. The diode I/V is calibrated, not literal amperes,
// so preserve its former strength at the old 470k equivalent feedback R.
template<class T> constexpr T feedbackResistance(bool sd,T drive){
 return sd?T(33000)+T(1000000)*drive*drive:T(51000)+T(500000)*drive*drive;
}
template<class T> constexpr T feedbackGain(T resistance){return T(1)+resistance/T(4700);}
template<class T> constexpr T diodeStrength(bool sd,T resistance){
 return (sd?T(5.2):T(4.3))*resistance/T(470000);
}
}
