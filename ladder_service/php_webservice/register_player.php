<?php
declare(strict_types=1);
require_once __DIR__ . '/keys.php';

header('Content-Type: application/json');
header('Cache-Control: no-store');

function player_registration_reply(int $status, array $response): void
{
    http_response_code($status);
    echo json_encode($response, JSON_INVALID_UTF8_SUBSTITUTE);
    exit;
}

if (($_SERVER['REQUEST_METHOD'] ?? '') !== 'POST') {
    header('Allow: POST');
    player_registration_reply(405, ['error' => 'Use POST to register a player.']);
}

$fields = [];
foreach (['owner_name', 'server_name', 'player_id', 'registration_token', 'agree'] as $name) {
    $value = $_POST[$name] ?? '';
    if (!is_string($value)) {
        player_registration_reply(422, ['error' => 'Invalid player registration.']);
    }
    $fields[$name] = trim($value);
}

$serverName = trim(keys_strip_color_codes($fields['server_name']));
$ownerName = $fields['owner_name'];
$playerId = strtolower($fields['player_id']);
$token = $fields['registration_token'];
if ($fields['agree'] !== '1' || $serverName === '' || strlen($serverName) > 64 ||
    $ownerName === '' || strlen($ownerName) > 64 ||
    !preg_match('/\A[0-9a-f]{8}-[0-9a-f]{4}-4[0-9a-f]{3}-[89ab][0-9a-f]{3}-[0-9a-f]{12}\z/', $playerId) ||
    !preg_match('/\A[0-9a-f]{64}\z/', $token)) {
    player_registration_reply(422, ['error' => 'Invalid player registration.']);
}

try {
    [$status, $response] = keys_register_player($serverName, $ownerName, $playerId, $token);
    player_registration_reply($status, $response);
} catch (RuntimeException $error) {
    error_log('Ladder player registration failed: ' . $error->getMessage());
    player_registration_reply(503, ['error' => 'Player registration is temporarily unavailable.']);
}
