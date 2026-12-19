using System.Text;
using PlaySwitch2.Interop;

namespace PlaySwitch2.Services;

public enum GameButton
{
    A, B, X, Y, L, R, ZL, ZR, Plus, Minus, LeftStick, RightStick
}

public enum PadButton
{
    Cross, Circle, Square, Triangle, L1, R1, L2, R2, L3, R3, Options, Create, Touchpad
}

public sealed class ButtonMappingService
{
    private const int GameButtonCount = 12;
    private const int TextBufferSize = 512;

    private readonly int[] _pads;

    private ButtonMappingService(int[] pads) => _pads = pads;

    public static ButtonMappingService CreateDefault()
    {
        var pads = new int[GameButtonCount];
        Check(NativeMethods.MappingDefault(pads, (nuint)pads.Length), "Cannot create default mapping");
        return new ButtonMappingService(pads);
    }

    public static ButtonMappingService Parse(string text)
    {
        ArgumentNullException.ThrowIfNull(text);
        var pads = new int[GameButtonCount];
        Check(NativeMethods.MappingParse(text, pads, (nuint)pads.Length), "Invalid button mapping");
        return new ButtonMappingService(pads);
    }

    public static ButtonMappingService ParseOrDefault(string? text) =>
        string.IsNullOrWhiteSpace(text) ? CreateDefault() : Parse(text);

    public PadButton PadFor(GameButton game) => (PadButton)_pads[(int)game];

    public ButtonMappingService Assign(GameButton game, PadButton pad)
    {
        var copy = (int[])_pads.Clone();
        Check(NativeMethods.MappingAssign(copy, (nuint)copy.Length, (int)game, (int)pad), "Cannot assign button");
        return new ButtonMappingService(copy);
    }

    public string Serialize()
    {
        var buffer = new byte[TextBufferSize];
        Check(NativeMethods.MappingSerialize(_pads, (nuint)_pads.Length, buffer, (nuint)buffer.Length),
            "Cannot serialize mapping");
        var length = Array.IndexOf(buffer, (byte)0);
        return Encoding.UTF8.GetString(buffer, 0, length < 0 ? buffer.Length : length);
    }

    private static void Check(int status, string context)
    {
        if (status != NativeMethods.StatusOk)
        {
            throw new NativeException($"{context}: {NativeMethods.ReadLastError()}");
        }
    }
}
