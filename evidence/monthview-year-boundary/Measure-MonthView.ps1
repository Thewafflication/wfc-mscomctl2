# Requires Windows PowerShell 5.1 in STA mode. The reference needs x86;
# the standalone probe loads the x64 WFC DLL directly by path.
param([string] $WfcOcx)

$ErrorActionPreference = 'Stop'
if ([Environment]::Is64BitProcess -ne [bool]$WfcOcx) {
    throw 'Use x86 PowerShell for the reference or x64 with -WfcOcx.'
}

$form = $null
$month = $null
try {
    if ($WfcOcx) {
Add-Type -TypeDefinition @"
using System;
using System.Runtime.InteropServices;

public static class StandaloneMonthView
{
    [ComImport, Guid("00000001-0000-0000-C000-000000000046")]
    [InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
    private interface IClassFactory
    {
        void CreateInstance(IntPtr outer, ref Guid iid,
            [MarshalAs(UnmanagedType.Interface)] out object instance);
    }

    [UnmanagedFunctionPointer(CallingConvention.StdCall)]
    private delegate int GetClassObject(ref Guid clsid, ref Guid iid,
        [MarshalAs(UnmanagedType.Interface)] out IClassFactory factory);

    [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
    private static extern IntPtr LoadLibrary(string path);
    // Keep the library loaded while this process uses its COM objects.

    [DllImport("kernel32.dll", ExactSpelling = true, SetLastError = true)]
    private static extern IntPtr GetProcAddress(IntPtr module, string name);

    public static object Create(string path)
    {
        IntPtr module = LoadLibrary(path);
        if (module == IntPtr.Zero)
            throw new System.ComponentModel.Win32Exception();
        IntPtr address = GetProcAddress(module, "DllGetClassObject");
        if (address == IntPtr.Zero)
            throw new System.ComponentModel.Win32Exception();
        var getClassObject = (GetClassObject)
            Marshal.GetDelegateForFunctionPointer(address, typeof(GetClassObject));
        Guid clsid = new Guid("AB9666ED-78F0-5E96-AFB3-A8667C357E80");
        Guid iid = typeof(IClassFactory).GUID;
        IClassFactory factory;
        Marshal.ThrowExceptionForHR(
            getClassObject(ref clsid, ref iid, out factory));
        try
        {
            Guid dispatch = new Guid("00020400-0000-0000-C000-000000000046");
            object instance;
            factory.CreateInstance(IntPtr.Zero, ref dispatch, out instance);
            return instance;
        }
        finally { Marshal.ReleaseComObject(factory); }
    }
}
"@
        $month = [StandaloneMonthView]::Create((Resolve-Path $WfcOcx).Path)
    } else {
Add-Type -AssemblyName System.Windows.Forms
Add-Type -ReferencedAssemblies System.Windows.Forms,System.Drawing -TypeDefinition @"
using System;
using System.Windows.Forms;

public sealed class MonthViewHost : AxHost
{
    public MonthViewHost() : base("232E456A-87C3-11D1-8BE3-0000F8754DA1") {}
    public object Control { get { return GetOcx(); } }
}
"@
        $form = New-Object Windows.Forms.Form
        $hosted = New-Object MonthViewHost
        $form.Controls.Add($hosted)
        $form.Opacity = 0
        $form.Show()
        $form.Hide()
        $month = $hosted.Control
    }

    $dispatch = $month.GetType()
    $invariant = [Globalization.CultureInfo]::InvariantCulture
    $operations = [ordered]@{
        Read = @(0)  # Records the baseline without a property write.
        DayOfWeek = @(0, 1, 2, 7, 8)
        Week = @(0, 1, 52, 53, 54)
    }
    foreach ($firstDay in 1, 2) {
        [void]$dispatch.InvokeMember('StartOfWeek', 'SetProperty', $null,
            $month, @($firstDay))
        foreach ($year in 2021, 2024) {
            $boundary = [datetime]::new($year, 1, 1)
            foreach ($offset in -2..2) {
                $value = $boundary.AddDays($offset)
                foreach ($property in $operations.Keys) {
                    foreach ($inputValue in $operations[$property]) {
                        [void]$dispatch.InvokeMember('Value', 'SetProperty',
                            $null, $month, @($value))
                        $before = $dispatch.InvokeMember('Week',
                            'GetProperty', $null, $month, @())
                        $errorNumber = 0
                        if ($property -ne 'Read') {
                            try {
                                [void]$dispatch.InvokeMember($property,
                                    'SetProperty', $null, $month,
                                    @($inputValue))
                            } catch {
                                $failure = $_.Exception.GetBaseException()
                                # 0x800A contains the Visual Basic error in its low word.
                                $isAutomationError = $failure -is
                                    [Runtime.InteropServices.COMException] -and
                                    ($failure.ErrorCode -shr 16) -eq -32758
                                if (!$isAutomationError) { throw }
                                $errorNumber = $failure.ErrorCode -band 0xffff
                            }
                        }
                        $after = $dispatch.InvokeMember('Value',
                            'GetProperty', $null, $month, @())
                        $week = $dispatch.InvokeMember('Week',
                            'GetProperty', $null, $month, @())
                        [pscustomobject][ordered]@{
                            start = $firstDay
                            value = $value.ToString('yyyy-MM-dd', $invariant)
                            property = $property
                            input = $inputValue
                            before = $before
                            after = $after.ToString('yyyy-MM-dd', $invariant)
                            week = $week
                            error = $errorNumber
                        }
                    }
                }
            }
        }
    }
} finally {
    if ($null -ne $form) {
        $form.Dispose()
    } elseif ($null -ne $month) {
        [void][Runtime.InteropServices.Marshal]::ReleaseComObject($month)
    }
}
