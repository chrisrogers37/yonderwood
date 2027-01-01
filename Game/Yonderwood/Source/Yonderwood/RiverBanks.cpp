#include "RiverBanks.h"
#include "LandscapeGrid.h"

namespace Farm::River
{
void ShapeWater(Clay& Water, int Index)
{
    V& P = Water.Points[Index];
    if (!NearCrossings(P.X, P.Y)) return;
    const double Shift = LipOffset(P.X, P.Y);
    const double SurfaceZ = Valley::Water(XY(P));
    P.Y += Shift;
    P.Z += Valley::Water(XY(P)) - SurfaceZ;

    const double Depth = Valley::Water(XY(P)) - Valley::Bed(XY(P));
    const double Deep = Ease(0., 39., Depth);
    const double Local = std::max(LaneWeight(P.Y - GapY), LaneWeight(P.Y - FordY));
    Color& C = Water.Colors[Index];
    Color Current = FMath::Lerp(Dye(0x53847b), Dye(0x174454), float(Deep));
    Current.A = C.A; // Retain wind displacement.
    C = FMath::Lerp(C, Current, float(Local * .8));
}

void FordRipples(Clay& Water)
{
    // Leave windows down to the gravel. Break each reflection into a
    // low, curved thread with a second glint just behind the first.
    FRandomStream R(1731);
    auto Tip = [](double X, double Y) { return V(X, Y, Valley::Water({X, Y}) + .4); };
    for (int I = 0; I < 38; ++I)
    {
        const double X = CenterX + R.FRandRange(-112, 112);
        const double Y = FordY + R.FRandRange(-115, 115);
        const double Span = R.FRandRange(4, 16);
        const double Bend = R.FRandRange(-3, 3);
        for (int J = 0; J < 2; ++J)
        {
            const double A = X + J * Span * .45;
            const double B = Y + J * 4.;
            const double Radius = J ? Span * .55 : Span;
            Color C = Dye(J ? 0x36706c : 0x7aa6a0, R.FRandRange(.52, .93));
            C.A = R.FRandRange(.18, .56);
            const V Left = Tip(A - Radius, B), Right = Tip(A + Radius, B + 2.);
            const V Low = Tip(A, B + Bend), High = Tip(A, B + Bend + R.FRandRange(.7, 2.));
            Water.Tri(Left, Low, High, C);
            Water.Tri(Low, Right, High, C);
        }
    }
}

namespace
{
// Fractured stone follows the sampled soil, including the slope along
// the stream. Bury its skirt and keep the takeoff surface low and flat.
void Stone(Clay& M, FRandomStream& R, Point P, double Across, double Along, double Rise, uint32 Tint)
{
    constexpr int Sides = 8;
    V Base[Sides], Rim[Sides];
    const V Up(0, 0, 1);
    const V Top = LandscapeGrid::Soil(P).Foot + Up * Rise;
    for (int I = 0; I < Sides; ++I)
    {
        const double A = I * (2. * UE_PI / Sides) + .32;
        const double Scale = R.FRandRange(.81, 1.12);
        const Point Offset(Across * Scale * FMath::Cos(A), Along * Scale * FMath::Sin(A));
        Base[I] = LandscapeGrid::Soil(P + Offset).Foot - Up * 2.;
        Rim[I] = LandscapeGrid::Soil(P + Offset * .76).Foot + Up * (Rise * R.FRandRange(.59, .91));
    }
    for (int I = 0; I < Sides; ++I)
    {
        const int J = (I + 1) % Sides;
        M.Quad(Base[I], Base[J], Rim[J], Rim[I], Dye(Tint, R.FRandRange(.39, .71)));
        M.Tri(Rim[I], Rim[J], Top, Dye(Tint, R.FRandRange(.78, 1.06)));
    }
}
}

void Shingle(Clay& Litter)
{
    // Isolated seed, no collision. Nest each pebble into the actual
    // terrain triangle, including the transition between bed and bank.
    FRandomStream R(1793);
    FRandomStream Rock(1737);
    for (int Side : {-1, 1})
    {
        // Each matching shelf has two broad dry faces. Small outcrops
        // frame the ends and leave the central line free on both banks.
        const double X = CenterX + Side * 207.;
        Stone(Litter, Rock, {X, GapY - 43.}, 59., 66., 3.6, 0xc6bda4);
        Stone(Litter, Rock, {X + Side * 6., GapY + 49.}, 54., 62., 3., 0xadafa2);
        for (int End : {-1, 1})
        {
            const double Y = GapY + End * 115.;
            Stone(Litter, Rock, {X - Side * 45., Y}, 35., 29., 14., 0x939387);
            Stone(Litter, Rock, {X + Side * 8., Y + 18. * End}, 33., 27., 10., 0xada688);
            Stone(Litter, Rock, {X - Side * 72., Y - 18. * End}, 21., 15., 9., 0x716c5a);
        }
        // Cobbles break the upstream and downstream margins where the
        // opaque sheet meets the exposed bed. Scatter a few inside each lip.
        for (int I = -6; I <= 6; ++I)
        {
            const Point P(CenterX + 22. * I + Rock.FRandRange(-6, 6),
                          FordY + Side * (112. + Rock.FRandRange(-23, 14)));
            const double Wet = FMath::Max(0., Valley::Water(P) - LandscapeGrid::Soil(P).Foot.Z);
            const double Radius = Rock.FRandRange(12., 25.);
            Stone(Litter, Rock, P, Radius, Radius * .81, Wet * (I % 3 ? .76 : 1.) + Rock.FRandRange(1., 6.),
                  I % 3 ? 0x627e73 : 0x8c9981);
        }
    }
    for (int Side : {-1, 1})
    {
        for (int I = 0; I < 84; ++I)
        {
            const bool Ford = I < 60;
            const double Across = Ford ? R.FRandRange(0, 242) : R.FRandRange(156, 254);
            const double Along = R.FRandRange(-109, 109);
            const Point P(CenterX + Side * Across, (Ford ? FordY : GapY) + Along);
            const LandscapeGrid::Soil Soil(P);
            const V Foot = Soil.Foot;
            const double Depth = Valley::Water(P) - Foot.Z;
            const double Size = R.FRandRange(3, 11);
            const uint32 Tint = Depth > 0. ? (I % 3 ? 0x497670 : 0x9bb39a)
                                         : (Ford ? 0xb5a37c : 0x79726c);
            const Color C = Dye(Tint, R.FRandRange(.58, 1.24));
            const V Top = Foot + Soil.Normal * (.35 * Size);
            const V Base = Foot - Soil.Normal * (.08 * Size);
            const V A = Soil.Along(I * 2.4) * Size;
            const V B = (Soil.Normal ^ A) * .72;
            Litter.Tri(Base + A, Base + B, Top, C);
            Litter.Tri(Base + B, Base - A, Top, C);
            Litter.Tri(Base - A, Base - B, Top, C);
            Litter.Tri(Base - B, Base + A, Top, C);
        }
    }
}
}
