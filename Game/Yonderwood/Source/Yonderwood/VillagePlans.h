#pragma once

#include "PlaceFrame.h"
#include <cstdint>

namespace Farm::Village
{
// Local centimetres. The pottery faces +Y and the mill faces -Y.
inline constexpr Places::Frame PotteryFrame{{-14340,-2670,-560},0};
inline constexpr Places::Frame MillFrame{{-4930,1300,-365},0};

struct Wall
{
    Places::Vec Center, Size;
};

inline constexpr Wall PotteryWall{{0,-341,155},{1170,652,346}};
inline constexpr Wall MillBase{{500,390,132},{1000,780,336}};
inline constexpr Wall MillUpper{{500,390,395},{1000,780,190}};
inline constexpr Wall AnnexWall{{-360,360,119},{720,600,302}};

struct Opening
{
    Places::Vec Sill;
    double Width, Height;

    // Left or right leaf edge, plus the reveal needed for its trim.
    constexpr double EdgeX(double side, double reveal=0) const
    {
        return Sill.X + side * (Width * .5 + reveal);
    }
};

inline constexpr Opening PotteryDoor{{-182,-1,3},120,212};
inline constexpr Opening MillDoor{{500,-22,5},192,235};
inline constexpr Opening LoftDoor{{500,-21,314},192,215};
inline constexpr Opening AnnexDoor{{-340,39,5},96,205};

inline constexpr Places::Vec PotterYard{-10,290,0};
inline constexpr Places::Vec Kiln{-455,182,0};
inline constexpr Places::Vec FergusContact{300,-310,124};
inline constexpr Places::Vec Spare{769,-59,58};
inline constexpr Places::Vec GrainTub{824,-103,0};
inline constexpr Places::Vec Sheaves{902,-60,0};
inline constexpr Places::Vec MillWall{MillBase.Center.X + MillBase.Size.X/2,260,171};
inline constexpr Places::Vec Axle{MillWall.X + 190,MillWall.Y,MillWall.Z};

inline constexpr std::uint32_t PotteryOak = 0x63412b, PotteryLime = 0xe2c69b;
inline constexpr std::uint32_t MillOak = 0x67412b, MillLime = 0xe5cea4;

struct RoofPlan
{
    // Along is the unit ridge direction. Step advances one course along
    // positive local X or Y, then down. Rotate the whole building via Frame.
    Places::Vec Peak, Along, Step;
    int Tiles, Rows;
    double SeatRun;
    std::uint32_t Soffit;
    double Offset;
    float Red, Green, Blue;

    constexpr double HalfSpan() const { return Tiles * 12.; } // 24 cm tiles
    constexpr double CourseRun() const { return Step.X + Step.Y; }
    constexpr double Pitch() const { return -Step.Z / CourseRun(); }
    constexpr double HeightAt(double run) const { return Peak.Z - run * Pitch(); }

    constexpr Places::Vec Fall(double side) const
    {
        return {Step.X * side, Step.Y * side, Step.Z};
    }

    constexpr Places::Vec Eave(double side) const
    {
        const auto delta = Fall(side);
        return {Peak.X + Rows * delta.X, Peak.Y + Rows * delta.Y, Peak.Z + Rows * delta.Z};
    }

    // Pivot about the wall seat, retaining the horizontal overhang.
    constexpr RoofPlan WithPitch(double risePerRun) const
    {
        RoofPlan result = *this;
        result.Peak.Z = HeightAt(SeatRun) + SeatRun * risePerRun;
        result.Step.Z = -CourseRun() * risePerRun;
        return result;
    }
};

inline constexpr RoofPlan PotteryRoof{
    {0,-341,554},{1,0,0},{0,20,-14},52,20,PotteryWall.Size.Y/2,
    0x402c22,.43,.21f,1.84f,3.22f};
inline constexpr RoofPlan DryingRoof{
    {383,-96,501},{0,1,0},{21,0,-21},16,10,209,
    0x402c22,.43,.21f,1.84f,3.22f};
inline constexpr RoofPlan MillRoof{
    {500,390,790},{0,1,0},{22,0,-13.2},38,25,MillUpper.Size.X/2,
    0x493324,.46,.39f,1.92f,4.8f};
inline constexpr RoofPlan AnnexRoof{
    {-380,360,450},{1,0,0},{0,20,-12},32,18,AnnexWall.Size.Y/2,
    0x493324,.46,.39f,1.92f,4.8f};
}
