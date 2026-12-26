param(
  [int]$Port = 47800
)

$ErrorActionPreference = 'Stop'
$uri = "ws://127.0.0.1:$Port/ws"
$ws = [System.Net.WebSockets.ClientWebSocket]::new()
$cts = [System.Threading.CancellationTokenSource]::new()
$ws.ConnectAsync([uri]$uri, $cts.Token).GetAwaiter().GetResult() | Out-Null
$script:nextId = 0

function Receive-WsMessage {
  $buffer = [byte[]]::new(65536)
  $stream = [System.IO.MemoryStream]::new()
  do {
    $segment = [ArraySegment[byte]]::new($buffer)
    $result = $ws.ReceiveAsync($segment, $cts.Token).GetAwaiter().GetResult()
    if ($result.MessageType -eq [System.Net.WebSockets.WebSocketMessageType]::Close) {
      throw 'WebSocket closed by host'
    }
    $stream.Write($buffer, 0, $result.Count)
  } while (-not $result.EndOfMessage)
  $text = [System.Text.Encoding]::UTF8.GetString($stream.ToArray())
  return ($text | ConvertFrom-Json -Depth 20)
}

function Send-WsRequest([string]$op, $payload = @{}) {
  $script:nextId++
  $id = $script:nextId
  $request = @{ id = $id; op = $op; payload = $payload } | ConvertTo-Json -Compress -Depth 8
  $bytes = [System.Text.Encoding]::UTF8.GetBytes($request)
  $ws.SendAsync(
    [ArraySegment[byte]]::new($bytes),
    [System.Net.WebSockets.WebSocketMessageType]::Text,
    $true,
    $cts.Token
  ).GetAwaiter().GetResult() | Out-Null
  while ($true) {
    $message = Receive-WsMessage
    if ($message.id -eq $id) {
      return $message
    }
  }
}

function First-LegalDirection($snapshot) {
  foreach ($candidate in @('up', 'down', 'left', 'right')) {
    if ($snapshot.legal_directions -contains $candidate) {
      return $candidate
    }
  }
  throw 'snapshot has no legal direction'
}

function Assert-True([bool]$condition, [string]$message) {
  if (-not $condition) {
    throw "ASSERT FAILED: $message"
  }
  Write-Host "PASS $message"
}

Assert-True $ws.State -eq [System.Net.WebSockets.WebSocketState]::Open 'WebSocket open'

$listed = Send-WsRequest 'list_rulesets'
Assert-True ($listed.ok -and $listed.result.rulesets.Count -eq 4) 'list_rulesets returns 4 rulesets'

$normal = Send-WsRequest 'new_game' @{ difficulty = 'normal'; seed = '7' }
Assert-True ($normal.ok -and $normal.result.snapshot.ruleset -eq 'std-v1') 'new_game normal creates std-v1'
Assert-True (($normal.result.snapshot.board | Where-Object { $_ -gt 0 }).Count -eq 2) 'normal opening has two tiles'
$initialBoard = @($normal.result.snapshot.board)
$direction = First-LegalDirection $normal.result.snapshot
$moved = Send-WsRequest 'move' @{ direction = $direction }
Assert-True ($moved.ok -and $moved.result.moved) 'legal move accepted'
Assert-True ($moved.result.snapshot.can_undo -eq $true) 'move enables undo'
$state = Send-WsRequest 'state'
Assert-True ($state.ok -and $state.result.snapshot.state_seq -eq $moved.result.snapshot.state_seq) 'state returns same state_seq'
$undone = Send-WsRequest 'undo'
Assert-True ($undone.ok -and $undone.result.undone -eq $true) 'undo returns undone=true'
Assert-True ((@($undone.result.snapshot.board) -join ',') -eq ($initialBoard -join ',')) 'undo restores exact initial board'

$easy = Send-WsRequest 'new_game' @{ difficulty = 'easy'; seed = '11' }
Assert-True ($easy.ok -and $easy.result.snapshot.ruleset -eq 'easy-v1') 'new_game easy creates easy-v1'
$policyHint = Send-WsRequest 'ai_move' @{ strength = 'normal' }
Assert-True ($policyHint.ok -and ($policyHint.result.direction -in @('up', 'down', 'left', 'right'))) 'easy policy AI returns a direction without weights'
$policyMove = Send-WsRequest 'move' @{ direction = $policyHint.result.direction }
Assert-True ($policyMove.ok -and $policyMove.result.moved) 'easy AI direction is legal'

$hell = Send-WsRequest 'new_game' @{ difficulty = 'hell'; seed = '42' }
Assert-True ($hell.ok -and $hell.result.snapshot.ruleset -eq 'hell-v1') 'new_game hell creates hell-v1'
$hellInitial = @($hell.result.snapshot.board)
$hellDirection = First-LegalDirection $hell.result.snapshot
$hellMoved = Send-WsRequest 'move' @{ direction = $hellDirection }
Assert-True ($hellMoved.ok -and $hellMoved.result.moved) 'hell move accepted'
Assert-True ($hellMoved.result.snapshot.can_undo -eq $true) 'hell keeps human undo enabled'
$hellAi = Send-WsRequest 'ai_move' @{ strength = 'normal' }
Assert-True ($hellAi.ok -and ($hellAi.result.direction -in @('up', 'down', 'left', 'right'))) 'hell adversarial AI returns a direction'
$hellUndo = Send-WsRequest 'undo'
Assert-True ($hellUndo.ok -and $hellUndo.result.undone -eq $true) 'hell undo succeeds'
Assert-True ((@($hellUndo.result.snapshot.board) -join ',') -eq ($hellInitial -join ',')) 'hell undo restores exact initial board'

$bad = Send-WsRequest 'new_game' @{ difficulty = 'impossible' }
Assert-True (-not $bad.ok -and $bad.error.code -eq 'bad_difficulty') 'bad difficulty produces structured error'

$ws.CloseAsync(
  [System.Net.WebSockets.WebSocketCloseStatus]::NormalClosure,
  'smoke done',
  $cts.Token
).GetAwaiter().GetResult() | Out-Null
Write-Host 'ALL PASS'
