#pragma once
struct Prompt {int start,bytes,command;};
inline constexpr Prompt probes[]={
{0,16384,0},{16384,15360,0},{31744,14336,0},{46080,22648,103}};
