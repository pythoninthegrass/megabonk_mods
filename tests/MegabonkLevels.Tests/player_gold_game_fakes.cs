// Stand-ins for the game types PlayerGold touches, so its no-live-player guard compiles without the game assemblies.
// MyPlayer's == mirrors UnityEngine.Object's destroyed-object semantics: a destroyed instance compares equal to null,
// which `?.` and ReferenceEquals bypass. That difference is what the gold command must respect after a run ends.
namespace Assets.Scripts.Actors.Player;

public class MyPlayer : UnityEngine.Object
{
    public static MyPlayer? Instance;

    public PlayerInventory? inventory;

    public bool DestroyedForTest { get; set; }

    public static bool operator ==(MyPlayer? left, MyPlayer? right) =>
        IsNull(left) == IsNull(right) && (IsNull(left) || ReferenceEquals(left, right));

    public static bool operator !=(MyPlayer? left, MyPlayer? right) => !(left == right);

    public override bool Equals(object? other) => ReferenceEquals(this, other);

    public override int GetHashCode() => System.Runtime.CompilerServices.RuntimeHelpers.GetHashCode(this);

    private static bool IsNull(MyPlayer? value) => ReferenceEquals(value, null) || value.DestroyedForTest;
}

public class PlayerInventory
{
    public static int maxGoldPerFrame = 100_000_000;

    public static int goldThisFrame;

    public int goldInt { get; set; }

    public void ChangeGold(int amount)
    {
        goldThisFrame += amount;
        goldInt += amount;
    }
}
