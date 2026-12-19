namespace MegabonkLevels.Tests;

public class HarnessCommandTests
{
    [Fact]
    public void Console_PreservesTheRawLine()
    {
        Assert.True(HarnessCommand.TryParse("""{"command":"console","line":"  help player  "}""", out var command, out var error), error);
        Assert.Equal(HarnessCommandKind.Console, command.Kind);
        Assert.Equal("console", command.Name);
        Assert.Equal("  help player  ", command.Line);
    }

    [Theory]
    [InlineData("""{"command":"console"}""")]
    [InlineData("""{"command":"console","line":""}""")]
    [InlineData("""{"command":"console","line":"   "}""")]
    [InlineData("""{"command":"console","line":null}""")]
    [InlineData("""{"command":"console","line":42}""")]
    public void Console_RejectsMissingOrEmptyLines(string json)
    {
        Assert.False(HarnessCommand.TryParse(json, out _, out var error));
        Assert.Equal("console needs a non-empty string field 'line'", error);
    }

    [Theory]
    [InlineData(true)]
    [InlineData(false)]
    public void Coordinates_RequiresAnExplicitBoolean(bool enabled)
    {
        Assert.True(HarnessCommand.TryParse($$"""{"command":"coordinates","enabled":{{enabled.ToString().ToLowerInvariant()}}}""", out var command, out var error), error);
        Assert.Equal(HarnessCommandKind.Coordinates, command.Kind);
        Assert.Equal(enabled, command.Enabled);
        Assert.False(HarnessCommand.TryParse("""{"command":"coordinates"}""", out _, out _));
        Assert.False(HarnessCommand.TryParse("""{"command":"coordinates","enabled":"on"}""", out _, out _));
    }

    [Theory]
    [InlineData("nearest")]
    [InlineData("all")]
    [InlineData("bosses")]
    public void TryParse_KillEnemies_CarriesTheTarget(string target)
    {
        Assert.True(HarnessCommand.TryParse($$"""{"command":"kill-enemies","target":"{{target}}"}""", out var command, out var error));
        Assert.Null(error);
        Assert.Equal(HarnessCommandKind.KillEnemies, command.Kind);
        Assert.Equal("kill-enemies", command.Name);
        Assert.Equal(target, command.KillTarget);
    }

    [Theory]
    [InlineData("""{"command":"kill-enemies"}""")]
    [InlineData("""{"command":"kill-enemies","target":"everyone"}""")]
    [InlineData("""{"command":"kill-enemies","target":3}""")]
    public void TryParse_KillEnemies_RejectsMissingOrUnknownTarget(string json)
    {
        Assert.False(HarnessCommand.TryParse(json, out _, out var error));
        Assert.NotNull(error);
    }

    [Fact]
    public void TryParse_SpawnEnemy_DefaultsToOneEnemyTenUnitsAhead()
    {
        Assert.True(HarnessCommand.TryParse("""{"command":"spawn-enemy","name":"Mummy"}""", out var command, out var error), error);
        Assert.Equal(HarnessCommandKind.SpawnEnemy, command.Kind);
        Assert.Equal("Mummy", command.Spawn.Name);
        Assert.Equal(10f, command.Spawn.Distance);
        Assert.Equal(1, command.Spawn.Count);
        Assert.False(command.Spawn.Boss);
        Assert.Equal(0f, command.Spawn.Lateral);
    }

    [Fact]
    public void TryParse_SpawnEnemy_CarriesLateralOffset()
    {
        Assert.True(HarnessCommand.TryParse("""{"command":"spawn-enemy","name":"Mummy","lateral":-8.5}""", out var command, out var error), error);
        Assert.Equal(-8.5f, command.Spawn.Lateral);
        Assert.False(HarnessCommand.TryParse("""{"command":"spawn-enemy","name":"Mummy","lateral":500}""", out _, out _));
    }

    [Fact]
    public void TryParse_SpawnEnemy_CarriesDistanceCountAndBoss()
    {
        Assert.True(HarnessCommand.TryParse("""{"command":"spawn-enemy","name":"Pharaoh1","distance":17.5,"count":3,"boss":true}""", out var command, out var error), error);
        Assert.Equal(17.5f, command.Spawn.Distance);
        Assert.Equal(3, command.Spawn.Count);
        Assert.True(command.Spawn.Boss);
    }

    [Theory]
    [InlineData("""{"command":"spawn-enemy"}""")]
    [InlineData("""{"command":"spawn-enemy","name":""}""")]
    [InlineData("""{"command":"spawn-enemy","name":"Mummy","distance":0}""")]
    [InlineData("""{"command":"spawn-enemy","name":"Mummy","distance":500}""")]
    [InlineData("""{"command":"spawn-enemy","name":"Mummy","count":0}""")]
    [InlineData("""{"command":"spawn-enemy","name":"Mummy","count":21}""")]
    public void TryParse_SpawnEnemy_RejectsBadFields(string json)
    {
        Assert.False(HarnessCommand.TryParse(json, out _, out var error));
        Assert.NotNull(error);
    }

    [Fact]
    public void TryParse_FinalStage_NeedsNoFields()
    {
        Assert.True(HarnessCommand.TryParse("""{"command":"final-stage"}""", out var command, out var error), error);
        Assert.Equal(HarnessCommandKind.FinalStage, command.Kind);
    }

    [Theory]
    [InlineData("play")]
    [InlineData("pause")]
    [InlineData("next")]
    [InlineData("prev")]
    [InlineData("list")]
    [InlineData("now")]
    public void TryParse_Music_CarriesTheAction(string action)
    {
        Assert.True(HarnessCommand.TryParse($$"""{"command":"music","action":"{{action}}"}""", out var command, out var error), error);
        Assert.Equal(HarnessCommandKind.Music, command.Kind);
        Assert.Equal("music", command.Name);
        Assert.Equal(action, command.Music.Action);
    }

    [Fact]
    public void TryParse_Music_TrackCarriesTheNumber()
    {
        Assert.True(HarnessCommand.TryParse("""{"command":"music","action":"track","track":12}""", out var command, out var error), error);
        Assert.Equal("track", command.Music.Action);
        Assert.Equal(12, command.Music.Track);
    }

    [Theory]
    [InlineData("""{"command":"music"}""")]
    [InlineData("""{"command":"music","action":"shuffle"}""")]
    [InlineData("""{"command":"music","action":3}""")]
    [InlineData("""{"command":"music","action":"track"}""")]
    [InlineData("""{"command":"music","action":"track","track":"2"}""")]
    [InlineData("""{"command":"music","action":"track","track":0}""")]
    [InlineData("""{"command":"music","action":"track","track":-1}""")]
    public void TryParse_Music_RejectsMissingUnknownOrBadTrack(string json)
    {
        Assert.False(HarnessCommand.TryParse(json, out _, out var error));
        Assert.NotNull(error);
    }

    [Theory]
    [InlineData("decode")]
    [InlineData("native-info")]
    [InlineData("native-tone")]
    [InlineData("native-play")]
    [InlineData("radio-next")]
    [InlineData("seek")]
    [InlineData("menu-music")]
    [InlineData("stage-music")]
    [InlineData("play")]
    [InlineData("status")]
    [InlineData("pitch")]
    [InlineData("lowpass")]
    [InlineData("detach")]
    public void TryParse_MusicProbe_PreservesArguments(string action)
    {
        var json = $$"""{"command":"music-probe","action":"{{action}}","path":"06.01 Screamer.mp3","variant":"il2cpp","value":0.55}""";
        Assert.True(HarnessCommand.TryParse(json, out var command, out var error));
        Assert.Null(error);
        Assert.Equal(HarnessCommandKind.MusicProbe, command.Kind);
        Assert.Equal("music-probe", command.Name);
        Assert.Equal("06.01 Screamer.mp3", command.Path);
        Assert.Equal(action, command.Input.Action);
        Assert.Equal("il2cpp", command.Input.Variant);
        Assert.Equal(0.55f, command.Input.Value);
    }

    [Theory]
    [InlineData("""{"command":"music-probe"}""")]
    [InlineData("""{"command":"music-probe","action":"unknown"}""")]
    [InlineData("""{"command":"music-probe","action":"pitch","value":"half"}""")]
    public void TryParse_MusicProbe_RejectsInvalidArguments(string json)
    {
        Assert.False(HarnessCommand.TryParse(json, out _, out var error));
        Assert.NotNull(error);
    }

    [Fact]
    public void TryParse_LoadLevel_ReturnsKindAndPath()
    {
        var ok = HarnessCommand.TryParse("""{"command":"load-level","path":"/tmp/a.mblevel.json"}""", out var command, out var error);

        Assert.True(ok);
        Assert.Null(error);
        Assert.Equal(HarnessCommandKind.LoadLevel, command.Kind);
        Assert.Equal("/tmp/a.mblevel.json", command.Path);
    }

    [Fact]
    public void TryParse_NewLevel_DefaultsToAForestSevenBySevenGrid()
    {
        var ok = HarnessCommand.TryParse("""{"command":"new-level"}""", out var command, out var error);

        Assert.True(ok);
        Assert.Null(error);
        Assert.Equal(HarnessCommandKind.NewLevel, command.Kind);
        Assert.Null(command.Path);
        Assert.Equal(new NewLevelArgs((int)EMap.Forest, 0, 0, 7), command.NewLevel);
    }

    [Fact]
    public void TryParse_NewLevel_ReadsNameMapStageTierAndSize()
    {
        var ok = HarnessCommand.TryParse("""{"command":"new-level","level":"arena","map":64,"stageIndex":1,"tier":2,"size":9}""", out var command, out _);

        Assert.True(ok);
        Assert.Equal("arena", command.Path);
        Assert.Equal(new NewLevelArgs(64, 1, 2, 9), command.NewLevel);
    }

    [Theory]
    [InlineData("""{"command":"new-level","size":2}""", "size")]
    [InlineData("""{"command":"new-level","size":"big"}""", "size")]
    [InlineData("""{"command":"new-level","map":3}""", "map")]
    [InlineData("""{"command":"new-level","stageIndex":-1}""", "stageIndex")]
    [InlineData("""{"command":"new-level","tier":-1}""", "tier")]
    [InlineData("""{"command":"new-level","level":""}""", "level")]
    public void TryParse_NewLevel_RejectsInvalidArgumentsNamingTheField(string json, string expectedFragment)
    {
        var ok = HarnessCommand.TryParse(json, out _, out var error);

        Assert.False(ok);
        Assert.Contains(expectedFragment, error);
    }

    [Fact]
    public void TryParse_Screenshot_ReturnsKindAndPath()
    {
        var ok = HarnessCommand.TryParse("""{"command":"screenshot","path":"C:\\shots\\one.png"}""", out var command, out _);

        Assert.True(ok);
        Assert.Equal(HarnessCommandKind.Screenshot, command.Kind);
        Assert.Equal("C:\\shots\\one.png", command.Path);
    }

    [Fact]
    public void TryParse_LoadBundle_ReturnsKindAndPath()
    {
        var ok = HarnessCommand.TryParse("""{"command":"load-bundle","path":"C:\\packs\\testprop"}""", out var command, out var error);

        Assert.True(ok);
        Assert.Null(error);
        Assert.Equal(HarnessCommandKind.LoadBundle, command.Kind);
        Assert.Equal("C:\\packs\\testprop", command.Path);
        Assert.Equal("load-bundle", command.Name);
    }

    [Fact]
    public void TryParse_ShaderReport_ReturnsKind()
    {
        var ok = HarnessCommand.TryParse("""{"command":"shader-report"}""", out var command, out var error);

        Assert.True(ok);
        Assert.Null(error);
        Assert.Equal(HarnessCommandKind.ShaderReport, command.Kind);
        Assert.Equal("shader-report", command.Name);
    }

    [Theory]
    [InlineData("""{"command":"state"}""", "state")]
    [InlineData("""{"command":"load-level","path":"a"}""", "load-level")]
    [InlineData("""{"command":"editor","enabled":true}""", "editor")]
    [InlineData("""{"command":"camera","position":[1,2,3],"rotation":[4,5,6]}""", "camera")]
    public void TryParse_RecordsTheWireName(string json, string expected)
    {
        Assert.True(HarnessCommand.TryParse(json, out var command, out _));
        Assert.Equal(expected, command.Name);
    }

    [Fact]
    public void TryParse_Quit_NeedsNoPath()
    {
        var ok = HarnessCommand.TryParse("""{"command":"quit"}""", out var command, out _);

        Assert.True(ok);
        Assert.Equal(HarnessCommandKind.Quit, command.Kind);
        Assert.Null(command.Path);
    }

    [Theory]
    [InlineData("freeze", HarnessCommandKind.Freeze)]
    [InlineData("resume", HarnessCommandKind.Resume)]
    [InlineData("camera-clear", HarnessCommandKind.CameraClear)]
    [InlineData("invulnerable", HarnessCommandKind.Invulnerable)]
    [InlineData("vulnerable", HarnessCommandKind.Vulnerable)]
    [InlineData("kill", HarnessCommandKind.Kill)]
    [InlineData("restart-run", HarnessCommandKind.RestartRun)]
    [InlineData("press-death-confirm", HarnessCommandKind.PressDeathConfirm)]
    [InlineData("press-summary-restart", HarnessCommandKind.PressSummaryRestart)]
    [InlineData("steam-ready", HarnessCommandKind.SteamReady)]
    [InlineData("state", HarnessCommandKind.State)]
    public void TryParse_ArglessCommands_NeedNoPath(string name, HarnessCommandKind expected)
    {
        var ok = HarnessCommand.TryParse($$"""{"command":"{{name}}"}""", out var command, out var error);

        Assert.True(ok);
        Assert.Null(error);
        Assert.Equal(expected, command.Kind);
        Assert.Null(command.Path);
    }

    [Theory]
    [InlineData("true", true)]
    [InlineData("false", false)]
    public void TryParse_Editor_ReadsTheEnabledFlag(string enabled, bool expected)
    {
        var ok = HarnessCommand.TryParse($$"""{"command":"editor","enabled":{{enabled}}}""", out var command, out var error);

        Assert.True(ok);
        Assert.Null(error);
        Assert.Equal(HarnessCommandKind.Editor, command.Kind);
        Assert.Equal(expected, command.Enabled);
        Assert.Null(command.Path);
    }

    [Theory]
    [InlineData("""{"command":"editor"}""")]
    [InlineData("""{"command":"editor","enabled":"yes"}""")]
    [InlineData("""{"command":"editor","enabled":null}""")]
    public void TryParse_Editor_MissingOrNonBooleanEnabled_IsRejected(string json)
    {
        var ok = HarnessCommand.TryParse(json, out _, out var error);

        Assert.False(ok);
        Assert.Contains("enabled", error);
    }

    [Theory]
    [InlineData("true", true)]
    [InlineData("false", false)]
    public void TryParse_Heartbeat_ReadsTheEnabledFlag(string enabled, bool expected)
    {
        var ok = HarnessCommand.TryParse($$"""{"command":"heartbeat","enabled":{{enabled}}}""", out var command, out var error);

        Assert.True(ok);
        Assert.Null(error);
        Assert.Equal(HarnessCommandKind.Heartbeat, command.Kind);
        Assert.Equal(expected, command.Enabled);
        Assert.Null(command.Path);
    }

    [Theory]
    [InlineData("""{"command":"heartbeat"}""")]
    [InlineData("""{"command":"heartbeat","enabled":"yes"}""")]
    [InlineData("""{"command":"heartbeat","enabled":1}""")]
    [InlineData("""{"command":"heartbeat","enabled":null}""")]
    public void TryParse_Heartbeat_MissingOrNonBooleanEnabled_IsRejected(string json)
    {
        var ok = HarnessCommand.TryParse(json, out _, out var error);

        Assert.False(ok);
        Assert.Contains("enabled", error);
    }

    [Theory]
    [InlineData("true", true)]
    [InlineData("false", false)]
    public void TryParse_Cells_ReadsTheEnabledFlag(string enabled, bool expected)
    {
        var ok = HarnessCommand.TryParse($$"""{"command":"cells","enabled":{{enabled}}}""", out var command, out var error);

        Assert.True(ok);
        Assert.Null(error);
        Assert.Equal(HarnessCommandKind.Cells, command.Kind);
        Assert.Equal(expected, command.Enabled);
        Assert.Null(command.Path);
    }

    [Theory]
    [InlineData("""{"command":"cells"}""")]
    [InlineData("""{"command":"cells","enabled":"yes"}""")]
    [InlineData("""{"command":"cells","enabled":1}""")]
    [InlineData("""{"command":"cells","enabled":null}""")]
    public void TryParse_Cells_MissingOrNonBooleanEnabled_IsRejected(string json)
    {
        var ok = HarnessCommand.TryParse(json, out _, out var error);

        Assert.False(ok);
        Assert.Contains("enabled", error);
    }

    [Fact]
    public void TryParse_Camera_ReturnsPositionAndEulerRotation()
    {
        var ok = HarnessCommand.TryParse("""{"command":"camera","position":[1.5,200,-3],"rotation":[90,0,45.5]}""", out var command, out var error);

        Assert.True(ok);
        Assert.Null(error);
        Assert.Equal(HarnessCommandKind.Camera, command.Kind);
        Assert.Equal(new CameraPose(1.5f, 200f, -3f, 90f, 0f, 45.5f), command.Pose);
    }

    [Theory]
    [InlineData("""{"command":"camera"}""", "position")]
    [InlineData("""{"command":"camera","position":[1,2,3]}""", "rotation")]
    [InlineData("""{"command":"camera","position":[1,2],"rotation":[0,0,0]}""", "position")]
    [InlineData("""{"command":"camera","position":[1,2,3],"rotation":[0,0,0,0]}""", "rotation")]
    [InlineData("""{"command":"camera","position":[1,"a",3],"rotation":[0,0,0]}""", "position")]
    [InlineData("""{"command":"camera","position":"1,2,3","rotation":[0,0,0]}""", "position")]
    public void TryParse_CameraWithoutUsableVectors_FailsNamingTheField(string json, string expectedFragment)
    {
        var ok = HarnessCommand.TryParse(json, out _, out var error);

        Assert.False(ok);
        Assert.Contains(expectedFragment, error);
    }

    [Fact]
    public void TryParse_IgnoresUnknownFields()
    {
        var ok = HarnessCommand.TryParse("""{"command":"quit","id":7}""", out var command, out _);

        Assert.True(ok);
        Assert.Equal(HarnessCommandKind.Quit, command.Kind);
    }

    [Theory]
    [InlineData("""{"command":"load-level"}""", "path")]
    [InlineData("""{"command":"load-level","path":""}""", "path")]
    [InlineData("""{"command":"screenshot","path":"  "}""", "path")]
    [InlineData("""{"command":"load-level","path":3}""", "path")]
    [InlineData("""{"command":"load-bundle"}""", "path")]
    public void TryParse_PathCommandWithoutUsablePath_FailsNamingPath(string json, string expectedFragment)
    {
        var ok = HarnessCommand.TryParse(json, out _, out var error);

        Assert.False(ok);
        Assert.Contains(expectedFragment, error);
    }

    [Theory]
    [InlineData("""{"command":"reboot"}""", "reboot")]
    [InlineData("""{"command":"Quit"}""", "Quit")]
    public void TryParse_UnknownCommand_FailsNamingTheCommand(string json, string expectedFragment)
    {
        var ok = HarnessCommand.TryParse(json, out _, out var error);

        Assert.False(ok);
        Assert.Contains(expectedFragment, error);
    }

    [Theory]
    [InlineData("")]
    [InlineData("   ")]
    [InlineData("not json")]
    [InlineData("{")]
    [InlineData("[]")]
    [InlineData("null")]
    [InlineData("""{"path":"x"}""")]
    [InlineData("""{"command":5}""")]
    public void TryParse_MalformedInput_FailsWithoutThrowing(string json)
    {
        var ok = HarnessCommand.TryParse(json, out _, out var error);

        Assert.False(ok);
        Assert.False(string.IsNullOrEmpty(error));
    }

    [Fact]
    public void TryParse_KeyTap_ReadsKeyAndModifiers()
    {
        var ok = HarnessCommand.TryParse("""{"command":"key","action":"tap","key":"R","modifiers":["LeftShift"]}""", out var command, out var error);

        Assert.True(ok);
        Assert.Null(error);
        Assert.Equal(HarnessCommandKind.Key, command.Kind);
        Assert.Equal("key", command.Name);
        Assert.Equal("tap", command.Input.Action);
        Assert.Equal("R", command.Input.Key);
        Assert.Equal(new[] { "LeftShift" }, command.Input.Modifiers);
    }

    [Theory]
    [InlineData("tap")]
    [InlineData("down")]
    [InlineData("up")]
    public void TryParse_Key_AcceptsEachAction(string action)
    {
        var ok = HarnessCommand.TryParse($$"""{"command":"key","action":"{{action}}","key":"Escape"}""", out var command, out _);

        Assert.True(ok);
        Assert.Equal(action, command.Input.Action);
        Assert.Empty(command.Input.Modifiers);
    }

    [Theory]
    [InlineData("""{"command":"key","key":"R"}""", "action")]
    [InlineData("""{"command":"key","action":"hold","key":"R"}""", "hold")]
    [InlineData("""{"command":"key","action":"tap"}""", "key")]
    [InlineData("""{"command":"key","action":"tap","key":5}""", "key")]
    [InlineData("""{"command":"key","action":"tap","key":"r"}""", "r")]
    [InlineData("""{"command":"key","action":"tap","key":"NotAKey"}""", "NotAKey")]
    [InlineData("""{"command":"key","action":"down","key":"R","modifiers":["LeftShift"]}""", "modifiers")]
    [InlineData("""{"command":"key","action":"tap","key":"R","modifiers":["Bogus"]}""", "Bogus")]
    [InlineData("""{"command":"key","action":"tap","key":"R","modifiers":"LeftShift"}""", "modifiers")]
    [InlineData("""{"command":"key","action":"tap","key":"R","modifiers":[1]}""", "modifiers")]
    public void TryParse_KeyInvalid_IsRejectedNamingTheProblem(string json, string expectedFragment)
    {
        var ok = HarnessCommand.TryParse(json, out _, out var error);

        Assert.False(ok);
        Assert.Contains(expectedFragment, error);
    }

    [Fact]
    public void TryParse_MouseMove_ReadsCoordinates()
    {
        var ok = HarnessCommand.TryParse("""{"command":"mouse","action":"move","x":960,"y":540.5}""", out var command, out var error);

        Assert.True(ok);
        Assert.Null(error);
        Assert.Equal(HarnessCommandKind.Mouse, command.Kind);
        Assert.Equal("move", command.Input.Action);
        Assert.Equal(960f, command.Input.X);
        Assert.Equal(540.5f, command.Input.Y);
    }

    [Theory]
    [InlineData("click")]
    [InlineData("down")]
    [InlineData("up")]
    public void TryParse_MouseButtonActions_DefaultToTheLeftButtonWithoutAMove(string action)
    {
        var ok = HarnessCommand.TryParse($$"""{"command":"mouse","action":"{{action}}"}""", out var command, out _);

        Assert.True(ok);
        Assert.Equal(0, command.Input.Button);
        Assert.Null(command.Input.X);
        Assert.Null(command.Input.Y);
    }

    [Fact]
    public void TryParse_MouseClick_ReadsButtonAndMoveFirstPosition()
    {
        var ok = HarnessCommand.TryParse("""{"command":"mouse","action":"click","button":1,"x":10,"y":20}""", out var command, out _);

        Assert.True(ok);
        Assert.Equal(1, command.Input.Button);
        Assert.Equal(10f, command.Input.X);
        Assert.Equal(20f, command.Input.Y);
    }

    [Fact]
    public void TryParse_MouseScroll_ReadsDeltaAndMoveFirstPosition()
    {
        var ok = HarnessCommand.TryParse("""{"command":"mouse","action":"scroll","delta":2,"x":10,"y":20}""", out var command, out var error);

        Assert.True(ok);
        Assert.Null(error);
        Assert.Equal("scroll", command.Input.Action);
        Assert.Equal(2f, command.Input.Value);
        Assert.Equal(10f, command.Input.X);
        Assert.Equal(20f, command.Input.Y);
    }

    [Fact]
    public void TryParse_MouseScroll_WithoutAPositionLeavesThePointer()
    {
        var ok = HarnessCommand.TryParse("""{"command":"mouse","action":"scroll","delta":-1.5}""", out var command, out _);

        Assert.True(ok);
        Assert.Equal(-1.5f, command.Input.Value);
        Assert.Null(command.Input.X);
        Assert.Null(command.Input.Y);
    }

    [Fact]
    public void TryParse_MouseClear_NeedsNoCoordinates()
    {
        var ok = HarnessCommand.TryParse("""{"command":"mouse","action":"clear"}""", out var command, out _);

        Assert.True(ok);
        Assert.Equal("clear", command.Input.Action);
    }

    [Theory]
    [InlineData("""{"command":"mouse"}""", "action")]
    [InlineData("""{"command":"mouse","action":"drag"}""", "drag")]
    [InlineData("""{"command":"mouse","action":"move"}""", "x")]
    [InlineData("""{"command":"mouse","action":"move","x":1}""", "y")]
    [InlineData("""{"command":"mouse","action":"move","x":"1","y":2}""", "x")]
    [InlineData("""{"command":"mouse","action":"click","x":1}""", "y")]
    [InlineData("""{"command":"mouse","action":"click","y":1}""", "x")]
    [InlineData("""{"command":"mouse","action":"scroll"}""", "delta")]
    [InlineData("""{"command":"mouse","action":"scroll","delta":"up"}""", "delta")]
    [InlineData("""{"command":"mouse","action":"scroll","delta":1,"x":1}""", "y")]
    [InlineData("""{"command":"mouse","action":"click","button":3}""", "button")]
    [InlineData("""{"command":"mouse","action":"click","button":-1}""", "button")]
    [InlineData("""{"command":"mouse","action":"down","button":"left"}""", "button")]
    [InlineData("""{"command":"mouse","action":"up","button":1.5}""", "button")]
    public void TryParse_MouseInvalid_IsRejectedNamingTheProblem(string json, string expectedFragment)
    {
        var ok = HarnessCommand.TryParse(json, out _, out var error);

        Assert.False(ok);
        Assert.Contains(expectedFragment, error);
    }

    [Fact]
    public void TryParse_Type_ReadsTextWithControlCharacters()
    {
        var ok = HarnessCommand.TryParse("""{"command":"type","text":"ab\b\n"}""", out var command, out var error);

        Assert.True(ok);
        Assert.Null(error);
        Assert.Equal(HarnessCommandKind.Type, command.Kind);
        Assert.Equal("ab\b\n", command.Input.Text);
    }

    [Fact]
    public void TryParse_Type_AcceptsExactlyTheMaximumLength()
    {
        var text = new string('a', HarnessCommand.MaxTypeLength);

        Assert.True(HarnessCommand.TryParse($$"""{"command":"type","text":"{{text}}"}""", out _, out _));
    }

    [Theory]
    [InlineData("""{"command":"type"}""")]
    [InlineData("""{"command":"type","text":""}""")]
    [InlineData("""{"command":"type","text":5}""")]
    public void TryParse_TypeWithoutText_IsRejectedNamingText(string json)
    {
        var ok = HarnessCommand.TryParse(json, out _, out var error);

        Assert.False(ok);
        Assert.Contains("text", error);
    }

    [Fact]
    public void TryParse_TypeOverTheMaximumLength_IsRejected()
    {
        var text = new string('a', HarnessCommand.MaxTypeLength + 1);

        var ok = HarnessCommand.TryParse($$"""{"command":"type","text":"{{text}}"}""", out _, out var error);

        Assert.False(ok);
        Assert.Contains("200", error);
    }

    [Fact]
    public void TryParse_TeleportPosition_ReturnsTheWorldPoint()
    {
        var ok = HarnessCommand.TryParse("""{"command":"teleport","position":[1.5,0,-200]}""", out var command, out var error);

        Assert.True(ok);
        Assert.Null(error);
        Assert.Equal(HarnessCommandKind.Teleport, command.Kind);
        Assert.Equal("teleport", command.Name);
        Assert.Equal(new[] { 1.5f, 0f, -200f }, command.Teleport.Position);
        Assert.Null(command.Teleport.Cell);
    }

    [Fact]
    public void TryParse_TeleportCell_ReturnsTheCell()
    {
        var ok = HarnessCommand.TryParse("""{"command":"teleport","cell":[3,12]}""", out var command, out var error);

        Assert.True(ok);
        Assert.Null(error);
        Assert.Equal(HarnessCommandKind.Teleport, command.Kind);
        Assert.Equal(new[] { 3, 12 }, command.Teleport.Cell);
        Assert.Null(command.Teleport.Position);
    }

    [Theory]
    [InlineData("""{"command":"teleport"}""", "position")]
    [InlineData("""{"command":"teleport","position":[1,2,3],"cell":[1,2]}""", "exactly one")]
    [InlineData("""{"command":"teleport","position":[1,2]}""", "position")]
    [InlineData("""{"command":"teleport","position":[1,2,3,4]}""", "position")]
    [InlineData("""{"command":"teleport","position":[1,"a",3]}""", "position")]
    [InlineData("""{"command":"teleport","cell":[1]}""", "cell")]
    [InlineData("""{"command":"teleport","cell":[1,2,3]}""", "cell")]
    [InlineData("""{"command":"teleport","cell":[1.5,2]}""", "cell")]
    [InlineData("""{"command":"teleport","cell":"1,2"}""", "cell")]
    public void TryParse_TeleportWithoutExactlyOneUsableTarget_FailsNamingTheField(string json, string expectedFragment)
    {
        var ok = HarnessCommand.TryParse(json, out _, out var error);

        Assert.False(ok);
        Assert.Contains(expectedFragment, error);
    }

    [Fact]
    public void TryParse_DismissLevelUp_DefaultsToTheFirstOffer()
    {
        var ok = HarnessCommand.TryParse("""{"command":"dismiss-levelup"}""", out var command, out var error);

        Assert.True(ok);
        Assert.Null(error);
        Assert.Equal(HarnessCommandKind.DismissLevelUp, command.Kind);
        Assert.Equal("dismiss-levelup", command.Name);
        Assert.Equal(0, command.Choice);
    }

    [Fact]
    public void TryParse_DismissLevelUp_CarriesTheChoice()
    {
        var ok = HarnessCommand.TryParse("""{"command":"dismiss-levelup","choice":3}""", out var command, out _);

        Assert.True(ok);
        Assert.Equal(3, command.Choice);
    }

    [Theory]
    [InlineData("""{"command":"dismiss-levelup","choice":-1}""")]
    [InlineData("""{"command":"dismiss-levelup","choice":1.5}""")]
    [InlineData("""{"command":"dismiss-levelup","choice":"first"}""")]
    public void TryParse_DismissLevelUpWithABadChoice_FailsNamingTheField(string json)
    {
        var ok = HarnessCommand.TryParse(json, out _, out var error);

        Assert.False(ok);
        Assert.Contains("choice", error);
    }

    [Fact]
    public void TryParse_DismissOffers_DefaultsToCloseWithoutChoosing()
    {
        var ok = HarnessCommand.TryParse("""{"command":"dismiss-offers"}""", out var command, out var error);

        Assert.True(ok);
        Assert.Null(error);
        Assert.Equal(HarnessCommandKind.DismissOffers, command.Kind);
        Assert.Equal("dismiss-offers", command.Name);
        Assert.Null(command.Offer);
        Assert.False(command.Skip);
    }

    [Fact]
    public void TryParse_DismissOffers_CarriesTheOfferAndSkip()
    {
        var ok = HarnessCommand.TryParse("""{"command":"dismiss-offers","choice":2,"skip":true}""", out var command, out _);

        Assert.True(ok);
        Assert.Equal(2, command.Offer);
        Assert.True(command.Skip);
    }

    [Fact]
    public void TryParse_DismissOffers_ZeroOfferIsDistinctFromAbsent()
    {
        var ok = HarnessCommand.TryParse("""{"command":"dismiss-offers","choice":0}""", out var command, out _);

        Assert.True(ok);
        Assert.Equal(0, command.Offer);
        Assert.False(command.Skip);
    }

    [Theory]
    [InlineData("""{"command":"dismiss-offers","choice":-1}""")]
    [InlineData("""{"command":"dismiss-offers","choice":1.5}""")]
    [InlineData("""{"command":"dismiss-offers","choice":"first"}""")]
    public void TryParse_DismissOffersWithABadChoice_FailsNamingTheField(string json)
    {
        var ok = HarnessCommand.TryParse(json, out _, out var error);

        Assert.False(ok);
        Assert.Contains("choice", error);
    }

    [Theory]
    [InlineData("""{"command":"dismiss-offers","skip":"yes"}""")]
    [InlineData("""{"command":"dismiss-offers","skip":1}""")]
    public void TryParse_DismissOffersWithABadSkip_FailsNamingTheField(string json)
    {
        var ok = HarnessCommand.TryParse(json, out _, out var error);

        Assert.False(ok);
        Assert.Contains("skip", error);
    }

    [Fact]
    public void TryParse_Interact_DefaultsToTheNearestInteractable()
    {
        var ok = HarnessCommand.TryParse("""{"command":"interact"}""", out var command, out var error);

        Assert.True(ok);
        Assert.Null(error);
        Assert.Equal(HarnessCommandKind.Interact, command.Kind);
        Assert.Equal("interact", command.Name);
        Assert.Null(command.Interact.Type);
        Assert.Null(command.Interact.MaxDistance);
        Assert.False(command.Interact.Force);
    }

    [Fact]
    public void TryParse_Interact_CarriesTheTypeFilterDistanceAndForce()
    {
        var ok = HarnessCommand.TryParse("""{"command":"interact","type":"Magnet","maxDistance":7.5,"force":true}""", out var command, out _);

        Assert.True(ok);
        Assert.Equal("Magnet", command.Interact.Type);
        Assert.Equal(7.5f, command.Interact.MaxDistance);
        Assert.True(command.Interact.Force);
    }

    [Theory]
    [InlineData("""{"command":"interact","type":""}""", "type")]
    [InlineData("""{"command":"interact","type":5}""", "type")]
    [InlineData("""{"command":"interact","maxDistance":"near"}""", "maxDistance")]
    [InlineData("""{"command":"interact","maxDistance":-1}""", "maxDistance")]
    [InlineData("""{"command":"interact","force":"yes"}""", "force")]
    public void TryParse_InteractWithUnusableArguments_FailsNamingTheField(string json, string expectedFragment)
    {
        var ok = HarnessCommand.TryParse(json, out _, out var error);

        Assert.False(ok);
        Assert.Contains(expectedFragment, error);
    }

    [Fact]
    public void KeyNames_ListsTheDocumentedGroupsAndNoDuplicates()
    {
        string[] expected =
        [
            "A", "Z", "Alpha0", "Alpha9", "Keypad0", "Keypad9", "F1", "F12", "UpArrow", "DownArrow", "LeftArrow", "RightArrow",
            "Escape", "Return", "Backspace", "Delete", "Space", "Tab",
            "LeftShift", "RightShift", "LeftControl", "RightControl", "LeftAlt", "RightAlt",
            "BackQuote", "PageUp", "PageDown", "Home", "End",
        ];

        Assert.All(expected, name => Assert.True(KeyNames.IsValid(name), name));
        Assert.Equal(KeyNames.All.Count, KeyNames.All.Distinct().Count());
        Assert.False(KeyNames.IsValid("a"));
        Assert.False(KeyNames.IsValid(null));
    }

    [Fact]
    public void TryParse_ClickWidget_ReadsTheName()
    {
        var ok = HarnessCommand.TryParse("""{"command":"click-widget","name":"Save"}""", out var command, out var error);

        Assert.True(ok);
        Assert.Null(error);
        Assert.Equal(HarnessCommandKind.ClickWidget, command.Kind);
        Assert.Equal("Save", command.Input.Text);
    }

    [Theory]
    [InlineData("""{"command":"click-widget"}""")]
    [InlineData("""{"command":"click-widget","name":""}""")]
    public void TryParse_ClickWidget_RejectsAMissingName(string json)
    {
        Assert.False(HarnessCommand.TryParse(json, out _, out var error));
        Assert.Contains("'name'", error);
    }

    [Fact]
    public void TryParse_PressButton_ReadsTheNameVerbatim()
    {
        var ok = HarnessCommand.TryParse("""{"command":"press-button","name":"UI/Shop/B_Buy[1]#2"}""", out var command, out var error);

        Assert.True(ok);
        Assert.Null(error);
        Assert.Equal(HarnessCommandKind.PressButton, command.Kind);
        Assert.Equal("UI/Shop/B_Buy[1]#2", command.Input.Text);
    }

    [Theory]
    [InlineData("""{"command":"press-button"}""")]
    [InlineData("""{"command":"press-button","name":""}""")]
    [InlineData("""{"command":"press-button","name":3}""")]
    public void TryParse_PressButton_RejectsAMissingName(string json)
    {
        Assert.False(HarnessCommand.TryParse(json, out _, out var error));
        Assert.Contains("'name'", error);
    }

    [Fact]
    public void TryParse_SaveLevel_LevelIsOptional()
    {
        Assert.True(HarnessCommand.TryParse("""{"command":"save-level"}""", out var bare, out _));
        Assert.Equal(HarnessCommandKind.SaveLevel, bare.Kind);
        Assert.Null(bare.Path);

        Assert.True(HarnessCommand.TryParse("""{"command":"save-level","level":"my level"}""", out var named, out var error));
        Assert.Null(error);
        Assert.Equal("my level", named.Path);
    }

    [Theory]
    [InlineData("""{"command":"save-level","level":""}""")]
    [InlineData("""{"command":"save-level","level":5}""")]
    public void TryParse_SaveLevel_RejectsABadLevel(string json)
    {
        Assert.False(HarnessCommand.TryParse(json, out _, out var error));
        Assert.Contains("'level'", error);
    }

    [Fact]
    public void TryParse_MaterialDump_ObjectIsOptional()
    {
        Assert.True(HarnessCommand.TryParse("""{"command":"material-dump"}""", out var bare, out _));
        Assert.Equal(HarnessCommandKind.MaterialDump, bare.Kind);
        Assert.Null(bare.Path);

        Assert.True(HarnessCommand.TryParse("""{"command":"material-dump","object":"Warehouse"}""", out var named, out var error));
        Assert.Null(error);
        Assert.Equal("Warehouse", named.Path);
    }

    [Theory]
    [InlineData("""{"command":"material-dump","object":""}""")]
    [InlineData("""{"command":"material-dump","object":5}""")]
    public void TryParse_MaterialDump_RejectsABadObject(string json)
    {
        Assert.False(HarnessCommand.TryParse(json, out _, out var error));
        Assert.Contains("'object'", error);
    }

    [Fact]
    public void TryParse_ListLevels_NeedsNoArguments()
    {
        Assert.True(HarnessCommand.TryParse("""{"command":"list-levels"}""", out var command, out _));
        Assert.Equal(HarnessCommandKind.ListLevels, command.Kind);
    }

    [Fact]
    public void TryParse_Palette_NeedsNoArguments()
    {
        Assert.True(HarnessCommand.TryParse("""{"command":"palette"}""", out var command, out _));
        Assert.Equal(HarnessCommandKind.Palette, command.Kind);
    }

    [Fact]
    public void TryParse_UiTree_NeedsNoArguments()
    {
        var ok = HarnessCommand.TryParse("""{"command":"ui-tree"}""", out var command, out _);

        Assert.True(ok);
        Assert.Equal(HarnessCommandKind.UiTree, command.Kind);
        Assert.Null(command.Input.X);
        Assert.Null(command.Input.Y);
    }

    [Fact]
    public void TryParse_UiTree_ReadsAPoint()
    {
        var ok = HarnessCommand.TryParse("""{"command":"ui-tree","x":120,"y":35.5}""", out var command, out _);

        Assert.True(ok);
        Assert.Equal(120f, command.Input.X);
        Assert.Equal(35.5f, command.Input.Y);
    }

    [Theory]
    [InlineData("""{"command":"ui-tree","x":1}""")]
    [InlineData("""{"command":"ui-tree","y":1}""")]
    public void TryParse_UiTree_RejectsAHalfPoint(string json)
    {
        Assert.False(HarnessCommand.TryParse(json, out _, out var error));
        Assert.Contains("missing number field", error);
    }

    [Fact]
    public void TryParse_UiButtons_NeedsNoArguments()
    {
        var ok = HarnessCommand.TryParse("""{"command":"ui-buttons"}""", out var command, out _);

        Assert.True(ok);
        Assert.Equal(HarnessCommandKind.UiButtons, command.Kind);
        Assert.Null(command.Input.X);
        Assert.Null(command.Input.Y);
    }

    [Fact]
    public void TryParse_UiButtons_ReadsAPoint()
    {
        var ok = HarnessCommand.TryParse("""{"command":"ui-buttons","x":120,"y":35.5}""", out var command, out _);

        Assert.True(ok);
        Assert.Equal(120f, command.Input.X);
        Assert.Equal(35.5f, command.Input.Y);
    }

    [Theory]
    [InlineData("""{"command":"ui-buttons","x":1}""")]
    [InlineData("""{"command":"ui-buttons","y":1}""")]
    public void TryParse_UiButtons_RejectsAHalfPoint(string json)
    {
        Assert.False(HarnessCommand.TryParse(json, out _, out var error));
        Assert.Contains("missing number field", error);
    }

    [Fact]
    public void TryParse_QueryObjects_ReadsTypeAndFields()
    {
        var ok = HarnessCommand.TryParse("""{"command":"query-objects","type":"MapData","fields":["eMap","icon"]}""", out var command, out var error);

        Assert.True(ok);
        Assert.Null(error);
        Assert.Equal(HarnessCommandKind.QueryObjects, command.Kind);
        Assert.Equal("query-objects", command.Name);
        Assert.Equal("MapData", command.Query.TypeName);
        Assert.Equal(new[] { "eMap", "icon" }, command.Query.Fields);
    }

    [Fact]
    public void TryParse_QueryObjects_FieldsDefaultToNone()
    {
        var ok = HarnessCommand.TryParse("""{"command":"query-objects","type":"MapData"}""", out var command, out _);

        Assert.True(ok);
        Assert.Empty(command.Query.Fields);
    }

    [Theory]
    [InlineData("""{"command":"query-objects"}""", "type")]
    [InlineData("""{"command":"query-objects","type":""}""", "type")]
    [InlineData("""{"command":"query-objects","type":5}""", "type")]
    [InlineData("""{"command":"query-objects","type":"MapData","fields":"eMap"}""", "fields")]
    [InlineData("""{"command":"query-objects","type":"MapData","fields":[1]}""", "fields")]
    [InlineData("""{"command":"query-objects","type":"MapData","fields":[""]}""", "fields")]
    public void TryParse_QueryObjectsWithUnusableArguments_FailsNamingTheField(string json, string expectedFragment)
    {
        Assert.False(HarnessCommand.TryParse(json, out _, out var error));
        Assert.Contains(expectedFragment, error);
    }

    [Fact]
    public void TryParse_QueryObjects_DepthDefaultsToZero()
    {
        var ok = HarnessCommand.TryParse("""{"command":"query-objects","type":"MapData"}""", out var command, out _);

        Assert.True(ok);
        Assert.Equal(0, command.Query.Depth);
    }

    [Fact]
    public void TryParse_QueryObjects_ReadsDepth()
    {
        var ok = HarnessCommand.TryParse("""{"command":"query-objects","type":"MapData","fields":["stages"],"depth":4}""", out var command, out var error);

        Assert.True(ok);
        Assert.Null(error);
        Assert.Equal(4, command.Query.Depth);
    }

    [Theory]
    [InlineData("""{"command":"query-objects","type":"MapData","depth":-1}""")]
    [InlineData("""{"command":"query-objects","type":"MapData","depth":"4"}""")]
    public void TryParse_QueryObjectsWithUnusableDepth_FailsNamingTheField(string json)
    {
        Assert.False(HarnessCommand.TryParse(json, out _, out var error));
        Assert.Contains("depth", error);
    }

    [Fact]
    public void TryParse_QueryObjects_DepthAboveTheWalkerCap_FailsNamingTheField()
    {
        var json = $$"""{"command":"query-objects","type":"MapData","depth":{{AssetDump.MaxDepth + 1}}}""";

        Assert.False(HarnessCommand.TryParse(json, out _, out var error));
        Assert.Contains("depth", error);
    }

    [Theory]
    [InlineData("true", true)]
    [InlineData("false", false)]
    public void TryParse_Spawns_ReadsTheEnabledFlag(string enabled, bool expected)
    {
        var ok = HarnessCommand.TryParse($$"""{"command":"spawns","enabled":{{enabled}}}""", out var command, out var error);

        Assert.True(ok);
        Assert.Null(error);
        Assert.Equal(HarnessCommandKind.Spawns, command.Kind);
        Assert.Equal(expected, command.Enabled);
        Assert.Null(command.Path);
    }

    [Theory]
    [InlineData("true", true)]
    [InlineData("false", false)]
    public void TryParse_Hud_ReadsTheEnabledFlag(string enabled, bool expected)
    {
        var ok = HarnessCommand.TryParse($$"""{"command":"hud","enabled":{{enabled}}}""", out var command, out var error);

        Assert.True(ok);
        Assert.Null(error);
        Assert.Equal(HarnessCommandKind.Hud, command.Kind);
        Assert.Equal(expected, command.Enabled);
        Assert.Null(command.Path);
    }

    [Theory]
    [InlineData("""{"command":"hud"}""")]
    [InlineData("""{"command":"hud","enabled":"yes"}""")]
    [InlineData("""{"command":"hud","enabled":null}""")]
    public void TryParse_Hud_MissingOrNonBooleanEnabled_IsRejected(string json)
    {
        var ok = HarnessCommand.TryParse(json, out _, out var error);

        Assert.False(ok);
        Assert.Contains("enabled", error);
    }

    [Theory]
    [InlineData("true", true)]
    [InlineData("false", false)]
    public void TryParse_CharacterScreen_ReadsTheEnabledFlag(string enabled, bool expected)
    {
        var ok = HarnessCommand.TryParse($$"""{"command":"character-screen","enabled":{{enabled}}}""", out var command, out var error);

        Assert.True(ok);
        Assert.Null(error);
        Assert.Equal(HarnessCommandKind.CharacterScreen, command.Kind);
        Assert.Equal(expected, command.Enabled);
    }

    [Fact]
    public void TryParse_LoadLevel_ReadsTheCharacterOverride()
    {
        var ok = HarnessCommand.TryParse("""{"command":"load-level","path":"p","character":"calcium"}""", out var command, out var error);

        Assert.True(ok);
        Assert.Null(error);
        Assert.Equal("calcium", command.Overrides.Character);
    }

    [Fact]
    public void TryParse_LoadLevel_WithoutCharacter_LeavesItNull()
    {
        HarnessCommand.TryParse("""{"command":"load-level","path":"p"}""", out var command, out _);

        Assert.Null(command.Overrides.Character);
    }

    [Fact]
    public void TryParse_LoadLevel_NullSeed_LeavesSeedingToTheGame()
    {
        var ok = HarnessCommand.TryParse("""{"command":"load-level","path":"p","seed":null}""", out var command, out var error);

        Assert.True(ok);
        Assert.Null(error);
        Assert.True(command.Overrides.Unseeded);
        Assert.Null(command.Overrides.Seed);
    }

    [Fact]
    public void TryParse_LoadLevel_WithoutSeed_IsNotUnseeded()
    {
        HarnessCommand.TryParse("""{"command":"load-level","path":"p"}""", out var command, out _);

        Assert.False(command.Overrides.Unseeded);
    }

    [Fact]
    public void TryParse_Spawns_WithoutEnabled_Fails()
    {
        var ok = HarnessCommand.TryParse("""{"command":"spawns"}""", out _, out var error);

        Assert.False(ok);
        Assert.Contains("enabled", error);
    }

    [Fact]
    public void TryParse_ItemWithoutAmount_IsAReadOfTheNamedItem()
    {
        var ok = HarnessCommand.TryParse("""{"command":"item","name":"Mirror"}""", out var command, out var error);

        Assert.True(ok);
        Assert.Null(error);
        Assert.Equal(HarnessCommandKind.Item, command.Kind);
        Assert.Equal("item", command.Name);
        Assert.Equal("Mirror", command.Item.Name);
        Assert.Null(command.Item.Amount);
    }

    [Theory]
    [InlineData(0)]
    [InlineData(3)]
    [InlineData(HarnessCommand.MaxItemAmount)]
    public void TryParse_ItemWithAmount_ReturnsTheExactAmount(int amount)
    {
        var ok = HarnessCommand.TryParse($$"""{"command":"item","name":"Feathers","amount":{{amount}}}""", out var command, out var error);

        Assert.True(ok);
        Assert.Null(error);
        Assert.Equal("Feathers", command.Item.Name);
        Assert.Equal(amount, command.Item.Amount);
    }

    [Theory]
    [InlineData("""{"command":"item"}""", "name")]
    [InlineData("""{"command":"item","name":""}""", "name")]
    [InlineData("""{"command":"item","name":5}""", "name")]
    [InlineData("""{"command":"item","name":"Mirror","amount":-1}""", "amount")]
    [InlineData("""{"command":"item","name":"Mirror","amount":1000}""", "amount")]
    [InlineData("""{"command":"item","name":"Mirror","amount":100000}""", "amount")]
    [InlineData("""{"command":"item","name":"Mirror","amount":1.5}""", "amount")]
    [InlineData("""{"command":"item","name":"Mirror","amount":"3"}""", "amount")]
    public void TryParse_ItemWithBadFields_FailsNamingTheField(string json, string field)
    {
        var ok = HarnessCommand.TryParse(json, out _, out var error);

        Assert.False(ok);
        Assert.Contains(field, error);
    }

    [Fact]
    public void TryParse_GoldWithoutAmount_IsARead()
    {
        var ok = HarnessCommand.TryParse("""{"command":"gold"}""", out var command, out var error);

        Assert.True(ok);
        Assert.Null(error);
        Assert.Equal(HarnessCommandKind.Gold, command.Kind);
        Assert.Equal("gold", command.Name);
        Assert.Null(command.Gold.Amount);
        Assert.False(command.Gold.Max);
    }

    [Theory]
    [InlineData(0)]
    [InlineData(250)]
    [InlineData(HarnessCommand.MaxGoldAmount)]
    public void TryParse_GoldWithAmount_ReturnsTheExactAmount(int amount)
    {
        var ok = HarnessCommand.TryParse($$"""{"command":"gold","amount":{{amount}}}""", out var command, out var error);

        Assert.True(ok);
        Assert.Null(error);
        Assert.Equal(amount, command.Gold.Amount);
        Assert.False(command.Gold.Max);
    }

    [Fact]
    public void TryParse_GoldWithMax_RequestsTheCap()
    {
        var ok = HarnessCommand.TryParse("""{"command":"gold","amount":"max"}""", out var command, out var error);

        Assert.True(ok);
        Assert.Null(error);
        Assert.True(command.Gold.Max);
        Assert.Null(command.Gold.Amount);
    }

    [Theory]
    [InlineData("""{"command":"gold","amount":-1}""")]
    [InlineData("""{"command":"gold","amount":1.5}""")]
    [InlineData("""{"command":"gold","amount":"lots"}""")]
    [InlineData("""{"command":"gold","amount":"MAX"}""")]
    [InlineData("""{"command":"gold","amount":true}""")]
        public void TryParse_GoldWithBadAmount_FailsNamingTheField(string json)
    {
        var ok = HarnessCommand.TryParse(json, out _, out var error);

        Assert.False(ok);
        Assert.Contains("amount", error);
    }

    [Fact]
    public void TryParse_SilverWithoutAmount_IsARead()
    {
        var ok = HarnessCommand.TryParse("""{"command":"silver"}""", out var command, out var error);

        Assert.True(ok);
        Assert.Null(error);
        Assert.Equal(HarnessCommandKind.Silver, command.Kind);
        Assert.Equal("silver", command.Name);
        Assert.Null(command.Silver.Amount);
    }

    [Theory]
    [InlineData(0)]
    [InlineData(14)]
    [InlineData(HarnessCommand.MaxSilverAmount)]
    public void TryParse_SilverWithAmount_ReturnsTheExactAmount(int amount)
    {
        var ok = HarnessCommand.TryParse($$"""{"command":"silver","amount":{{amount}}}""", out var command, out var error);

        Assert.True(ok);
        Assert.Null(error);
        Assert.Equal(amount, command.Silver.Amount);
    }

    [Theory]
    [InlineData("""{"command":"silver","amount":-1}""")]
    [InlineData("""{"command":"silver","amount":1.5}""")]
    [InlineData("""{"command":"silver","amount":"lots"}""")]
    [InlineData("""{"command":"silver","amount":true}""")]
    public void TryParse_SilverWithBadAmount_FailsNamingTheField(string json)
    {
        var ok = HarnessCommand.TryParse(json, out _, out var error);

        Assert.False(ok);
        Assert.Contains("amount", error);
    }

    [Fact]
    public void TryParse_SilverAboveTheCap_Fails()
    {
        var ok = HarnessCommand.TryParse($$"""{"command":"silver","amount":{{HarnessCommand.MaxSilverAmount + 1L}}}""", out _, out var error);

        Assert.False(ok);
        Assert.Contains("amount", error);
    }

    [Fact]
    public void TryParse_GoldAboveTheCap_Fails()
    {
        var ok = HarnessCommand.TryParse($$"""{"command":"gold","amount":{{HarnessCommand.MaxGoldAmount + 1L}}}""", out _, out var error);

        Assert.False(ok);
        Assert.Contains("amount", error);
    }

    [Theory]
    [InlineData("true", true)]
    [InlineData("false", false)]
    public void TryParse_GrindSlide_ReadsTheHeldFlag(string held, bool expected)
    {
        var ok = HarnessCommand.TryParse($$"""{"command":"grind-slide","held":{{held}}}""", out var command, out var error);

        Assert.True(ok);
        Assert.Null(error);
        Assert.Equal(HarnessCommandKind.GrindSlide, command.Kind);
        Assert.Equal("grind-slide", command.Name);
        Assert.Equal(expected, command.Held);
    }

    [Fact]
    public void TryParse_GrindSlide_WithoutHeld_ReturnsTheDevice()
    {
        var ok = HarnessCommand.TryParse("""{"command":"grind-slide"}""", out var command, out var error);

        Assert.True(ok);
        Assert.Null(error);
        Assert.Equal(HarnessCommandKind.GrindSlide, command.Kind);
        Assert.Null(command.Held);
    }

    [Theory]
    [InlineData("""{"command":"grind-slide","held":"down"}""")]
    [InlineData("""{"command":"grind-slide","held":1}""")]
    public void TryParse_GrindSlide_WithANonBooleanHeld_Fails(string json)
    {
        var ok = HarnessCommand.TryParse(json, out _, out var error);

        Assert.False(ok);
        Assert.Contains("held", error);
    }

    [Fact]
    public void TryParse_Kf1Light_ReadsWithoutAnyValue()
    {
        Assert.True(HarnessCommand.TryParse("""{"command":"kf1-light"}""", out var command, out var error), error);
        Assert.Equal(HarnessCommandKind.Kf1Light, command.Kind);
        Assert.Equal("kf1-light", command.Name);
        Assert.Null(command.Kf1Light.Ambient);
        Assert.Null(command.Kf1Light.SunStrength);
        Assert.Null(command.Kf1Light.SunFill);
    }

    [Fact]
    public void TryParse_Kf1Light_CarriesTheValuesItWasGiven()
    {
        var json = """{"command":"kf1-light","ambient":0.34,"sunStrength":0.55,"sunFill":0.2}""";

        Assert.True(HarnessCommand.TryParse(json, out var command, out var error), error);
        Assert.Equal(0.34f, command.Kf1Light.Ambient);
        Assert.Equal(0.55f, command.Kf1Light.SunStrength);
        Assert.Equal(0.2f, command.Kf1Light.SunFill);
    }

    [Fact]
    public void TryParse_Kf1Light_AllowsOneValueAlone()
    {
        Assert.True(HarnessCommand.TryParse("""{"command":"kf1-light","sunStrength":0.55}""", out var command, out var error), error);
        Assert.Null(command.Kf1Light.Ambient);
        Assert.Equal(0.55f, command.Kf1Light.SunStrength);
    }

    // The shader declares the sun as a plain float, so a probe can push a lit face past white; the ambient floor and the shadow share are Range(0,1).
    [Fact]
    public void TryParse_Kf1Light_AllowsAnOverbrightSun()
    {
        var json = """{"command":"kf1-light","ambient":0.3,"sunStrength":2.5,"sunFill":0.2}""";

        Assert.True(HarnessCommand.TryParse(json, out var command, out var error), error);
        Assert.Equal(2.5f, command.Kf1Light.SunStrength);
    }

    [Theory]
    [InlineData("""{"command":"kf1-light","ambient":1.5}""")]
    [InlineData("""{"command":"kf1-light","ambient":-0.1}""")]
    [InlineData("""{"command":"kf1-light","sunFill":1.2}""")]
    [InlineData("""{"command":"kf1-light","sunFill":-0.5}""")]
    [InlineData("""{"command":"kf1-light","sunStrength":-1}""")]
    [InlineData("""{"command":"kf1-light","sunStrength":9}""")]
    [InlineData("""{"command":"kf1-light","ambient":"dim"}""")]
    public void TryParse_Kf1Light_RejectsAValueOutsideItsRange(string json)
    {
        Assert.False(HarnessCommand.TryParse(json, out _, out var error));
        Assert.NotNull(error);
    }
}
