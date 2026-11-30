class KFOracleCapture extends Mutator config(KFOracle);

// Camera pose in Unreal units: pawn location, pawn yaw, and the controller view pitch (65536/turn).
struct OraclePose
{
    var string Id;
    var vector Loc;
    var int Yaw;
    var int ViewPitch;
};

var config array<OraclePose> Poses;
var config int FirstShotNumber;
var int Index;
var int Phase;
var int TickCount;
var bool bCheatsOn;
var bool bFoundPlayer;

event PostBeginPlay()
{
    Super.PostBeginPlay();
    if ( KFGameType(Level.Game) != None )
        KFGameType(Level.Game).bDisableZedSpawning = true;
    Phase = 0;
    Index = 0;
    bCheatsOn = false;
    Log("KFOracleCapture loaded; poses="$Poses.Length, 'LogKFOracle');
    SetTimer(3.0, true);
}

// Server-side local player: the human's controller is a PlayerController with a Pawn
// (bots are AIController, spectators have no Pawn). Player is client-side only, so it
// is None on the server controller and must not be required here.
function PlayerController GetMyPC()
{
    local Controller C;
    local PlayerController PC;

    for ( C = Level.ControllerList; C != None; C = C.NextController )
    {
        PC = PlayerController(C);
        if ( PC != None && (PC.Pawn != None || Phase == 90) )
            return PC;
    }
    return None;
}

function string DescribeControllers()
{
    local Controller C;
    local string S;
    local int N;

    N = 0;
    for ( C = Level.ControllerList; C != None; C = C.NextController )
    {
        N++;
        S $= "["$C$" pawn="$(C.Pawn != None)$" player="$C.bIsPlayer$"] ";
    }
    if ( N == 0 )
        return "EMPTY";
    return "n="$N$" "$S;
}

// Returning false is enough: the engine's CheckRelevance path removes the actor.
function bool CheckReplacement(Actor Other, out byte bSuperRelevant)
{
    if ( Other.IsA('ZombieVolume') || Other.IsA('KFMonster') )
        return false;
    return true;
}

event Timer()
{
    local PlayerController PC;

    TickCount++;
    if ( TickCount <= 8 )
    {
        Log("tick "$TickCount$" phase="$Phase$" controllers: "$DescribeControllers(), 'LogKFOracle');
    }

    PC = GetMyPC();
    if ( PC == None )
        return;

    if ( !bFoundPlayer )
    {
        bFoundPlayer = true;
        Log("found player controller; starting capture", 'LogKFOracle');
    }

    if ( Phase == 0 )
    {
        if ( !bCheatsOn )
        {
            PC.ConsoleCommand("enablecheats");
            PC.ConsoleCommand("god");
            bCheatsOn = true;
        }
        PC.ConsoleCommand("set HUD bHideHUD True");
        PC.SetWeaponHand("Hidden");
        PC.ConsoleCommand("ghost");
        Phase = 10;
        SetTimer(1.0, true);
        return;
    }

    if ( Phase == 10 )
    {
        if ( Index < Poses.Length )
        {
            PlacePose(PC, Index);
            Phase = 11;
            SetTimer(2.0, true);
        }
        return;
    }

    if ( Phase == 11 )
    {
        ShootPose(PC, Index);
        Index++;
        if ( Index >= Poses.Length )
        {
            Phase = 90;
            Log("KFOracleCapture done", 'LogKFOracle');
            SetTimer(5.0, true);
        }
        else
        {
            Phase = 10;
            SetTimer(1.0, true);
        }
        return;
    }

    if ( Phase == 90 )
    {
        // Let the final shot flush to disk, then quit so the Metal drawable tears down cleanly.
        SetTimer(0, false);
        PC.ConsoleCommand("quit");
    }
}

function PlacePose(PlayerController PC, int i)
{
    local rotator BodyRot;
    local rotator ViewRot;
    local Pawn P;

    P = PC.Pawn;
    P.Velocity = vect(0,0,0);
    BodyRot.Pitch = 0;
    BodyRot.Yaw = Poses[i].Yaw;
    BodyRot.Roll = 0;
    ViewRot.Pitch = Poses[i].ViewPitch;
    ViewRot.Yaw = Poses[i].Yaw;
    ViewRot.Roll = 0;
    P.SetLocation(Poses[i].Loc);
    P.SetRotation(BodyRot);
    PC.SetRotation(ViewRot);
    PC.ClientSetViewTarget(P);
}

function ShootPose(PlayerController PC, int i)
{
    local string Line;
    local vector A;
    local vector Eye;
    local rotator VR;
    local KFGameReplicationInfo GameInfo;
    local KFMonster Monster;
    local int Monsters;

    A = PC.Pawn.Location;
    VR = PC.Rotation;
    Eye = PC.Pawn.EyePosition();
    PC.ConsoleCommand("shot");
    Line = "POSE id="$Poses[i].Id;
    Line $= " shot=Shot"$Pad5(FirstShotNumber + i)$".bmp";
    Line $= " req="$Poses[i].Loc.X$","$Poses[i].Loc.Y$","$Poses[i].Loc.Z$","$Poses[i].Yaw$","$Poses[i].ViewPitch;
    Line $= " act="$A.X$","$A.Y$","$A.Z$","$VR.Yaw$","$VR.Pitch;
    Log(Line, 'LogKFOracle');
    foreach DynamicActors(class'KFMonster', Monster)
        Monsters++;
    GameInfo = KFGameReplicationInfo(Level.Game.GameReplicationInfo);
    if ( GameInfo != None )
        Log("FRAME id="$Poses[i].Id$" eye_z="$Eye.Z$" wave="$GameInfo.bWaveInProgress$" monsters="$Monsters$" body_yaw="$PC.Pawn.Rotation.Yaw, 'LogKFOracle');
}

function string Pad5(int N)
{
    local string S;
    S = string(N);
    while ( Len(S) < 5 )
        S = "0"$S;
    return S;
}

defaultproperties
{
    FriendlyName="KF Oracle Capture"
    Description="Places the player at scripted poses, hides the HUD and screenshots each one."
    bGameRelevant=True
    bAlwaysRelevant=True
}
