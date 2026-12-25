<#
.SYNOPSIS
    Send commands to a running appdemo2 through its named pipe.

.DESCRIPTION
    The Windows counterpart of "echo page 1 > /tmp/appdemo2.fifo". All the
    lines of one invocation travel over a single connection, which is both
    faster and more reliable than one "echo ... > \\.\pipe\appdemo2" per line:
    the application serves one client at a time, so back to back redirections
    can find the pipe busy.

    Replies are printed by the application itself, in the console it was
    started from, not here.

.PARAMETER Command
    The command lines to send. Read from the pipeline when not given.

.PARAMETER Server
    The machine hosting the pipe. The local one by default.

.PARAMETER TimeoutMs
    How long to wait for the pipe to accept the connection.

.EXAMPLE
    .\appdemo2ctl.ps1 'page 1' 'capture anim.png'

.EXAMPLE
    Get-Content -Encoding utf8 demo.actions | .\appdemo2ctl.ps1
#>
[CmdletBinding()]
param(
    [Parameter(Position = 0, ValueFromRemainingArguments = $true)]
    [string[]] $Command,
    [Parameter(ValueFromPipeline = $true)]
    [string] $InputLine,
    [string] $Server = '.',
    [int] $TimeoutMs = 3000
)

begin {
    $lines = New-Object System.Collections.Generic.List[string]
    if ($Command) { $Command | ForEach-Object { $lines.Add($_) } }
}
process {
    if ($PSBoundParameters.ContainsKey('InputLine')) { $lines.Add($InputLine) }
}
end {
    if ($lines.Count -eq 0) {
        Write-Error 'No command given. Pass them as arguments or on the pipeline.' -ErrorAction Continue
        exit 2
    }

    $operation = 'connect to'
    try {
        $pipe = [System.IO.Pipes.NamedPipeClientStream]::new(
            $Server, 'appdemo2', [System.IO.Pipes.PipeDirection]::Out)
        try {
            $pipe.Connect($TimeoutMs)
            $operation = 'send commands to'
            $writer = [System.IO.StreamWriter]::new($pipe)
            try {
                $writer.AutoFlush = $true
                foreach ($line in $lines) { $writer.WriteLine($line) }
            } finally {
                $writer.Dispose()
            }
        } finally {
            $pipe.Dispose()
        }
    } catch {
        Write-Error "Cannot $operation \\$Server\pipe\appdemo2 ($($_.Exception.Message))" -ErrorAction Continue
        exit 1
    }
    exit 0
}
