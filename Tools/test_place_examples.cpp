#include "../Game/Yonderwood/Source/Yonderwood/PlaceExamples.h"
#include "../Game/Yonderwood/Source/Yonderwood/PlaceRegistry.h"
#include "../Game/Yonderwood/Source/Yonderwood/PlaceBehavior.h"
#include <algorithm>
#include <cassert>
#include <cmath>

using namespace Farm::Places;

static void Near(Vec A, Vec B)
{
    assert(std::abs(A.X-B.X)<1e-7 && std::abs(A.Y-B.Y)<1e-7 && std::abs(A.Z-B.Z)<1e-7);
}

int main()
{
    const std::string Home="fixture.home", Other="fixture.neighbor";
    const std::string A=Join(Home,"yard.bell"), B=Join(Other,"yard.bell"), Pail=Join(Home,"pail.0");
    const Vec Seam{371,-913,61};
    Registry Rooms;
    for (unsigned Flags : {0u,1u,2u,3u,7u})
    {
        const bool HasHome=Flags&1, HasNeighbor=Flags&2, Both=HasHome&&HasNeighbor;
        Region Data=Example(HasHome,HasNeighbor,Flags&4);
        Anchor(Data,Seam);
        assert(Rooms.Load(Data));
        assert(bool(Rooms.FindPlace(Home))==HasHome);
        assert(bool(Rooms.FindPlace(Other))==HasNeighbor);
        assert(bool(Rooms.FindObject(A))==HasHome && bool(Rooms.FindObject(B))==HasNeighbor);
        assert(bool(Rooms.FindObject(Pail))==HasHome);
        assert(bool(Rooms.FindCrossing("fixture.crossing.road"))==Both);
        Farm::FarmObjects Hand;
        Behavior Props(Hand);
        auto Tick=[&](double Dt){ Hand.Advance(Dt); Props.Advance(Dt); };
        assert(Props.Bind(Data));
        if (HasHome)
        {
            assert(Rooms.FindObject(Join(Home,"yard.well"))->Type==Kind::GardenWell);
            assert(Rooms.FindObject(Pail)->Type==Kind::Pail);
            assert(Props.Draw(Join(Home,"yard.well"),Pail));
            assert(Props.Full(Pail));
            Tick(.94);
            assert(Props.Use(A) && !Props.Use(A));
            assert(!Props.Use(B));
            Tick(.9);
        }
        if (HasNeighbor)
        {
            assert(Rooms.FindObject(Join(Other,"yard.well"))->Type==Kind::DecorativeWell);
            assert(!Rooms.FindObject(Join(Other,"pail.0")));
            assert(Props.BellAge(B)>2.8 && Props.Use(B));
            assert(!Props.Draw(Join(Other,"yard.well"),Pail));
        }
        if (!Both) continue;
        const Crossing& Link=Data.Crossings.front();
        const auto* Destination=Rooms.Across(Link.A);
        assert(Destination && Destination->PlaceId==Other && !Destination->AtEnd);
        assert(Rooms.Across(*Destination)->PlaceId==Home);
        const Frame& First=Rooms.FindPlace(Home)->Pose;
        const Frame& Second=Rooms.FindPlace(Other)->Pose;
        Near(First.World(Rooms.FindRoute(Join(Home,"road"))->Points.back()),Seam);
        Near(Second.World(Rooms.FindRoute(Join(Other,"road"))->Points.front()),Seam);
        const Instance& Left=*Rooms.FindObject(A);
        const Instance& Right=*Rooms.FindObject(B);
        assert(Left.Type==Right.Type && Left.Type==Kind::Bell);
        Near(First.ObjectPoint(Left.At,Left.Yaw,{90,0,-118}),{Seam.X+320,Seam.Y,Seam.Z});
        Near(Second.ObjectPoint(Right.At,Right.Yaw,{90,0,-118}),{Seam.X-320,Seam.Y,Seam.Z});

        // Keep the state on its key when an author moves the socket and reorders the file.
        Tick(.45);
        for (auto& Area:Data.Places)
        {
            std::reverse(Area.Objects.begin(),Area.Objects.end());
            for (auto& Item:Area.Objects)
                if (Join(Area.Id,Item.Id)==B) Item.At.Y+=48;
        }
        std::reverse(Data.Places.begin(),Data.Places.end());
        assert(Rooms.Load(Data) && Props.Bind(Data));
        assert(Rooms.FindObject(B)->At.Y==368 && Props.BellAge(B)==.45 && Props.Full(Pail));
        assert(!Props.Use(B));
        Tick(1.44);
        assert(!Props.Use(A));
        Tick(.01);
        assert(Props.Use(A));
    }

    // One extra declaration and connection, no change to either existing place.
    auto Three=Example();
    auto Next=Three.Places.back();
    Next.Id="fixture.third";
    Next.Pose={{-520,0,0},180};
    Three.Places.push_back(Next);
    Three.Crossings.push_back({"fixture.crossing.next",{Other,"road",true},{Next.Id,"road",false}});
    Anchor(Three,Seam);
    Farm::FarmObjects Hand;
    Behavior Props(Hand);
    assert(Rooms.Load(Three) && Props.Bind(Three));
    const Vec EndpointBefore=Rooms.FindPlace(Other)->Pose.World(Rooms.FindRoute(Join(Other,"road"))->Points.back());
    const Vec EndpointAfter=Rooms.FindPlace(Next.Id)->Pose.World(Rooms.FindRoute(Join(Next.Id,"road"))->Points.front());
    Near(EndpointBefore,{Seam.X-520,Seam.Y,Seam.Z});
    Near(EndpointAfter,EndpointBefore);
    assert(Props.Use("fixture.third.yard.bell"));
    assert(Props.BellAge(B)==10 && Props.BellAge(A)==10);
    assert(Rooms.Across({Other,"road",true})->PlaceId==Next.Id);
}
