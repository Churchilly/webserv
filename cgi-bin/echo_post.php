<?php
$body = file_get_contents('php://input');
echo "Method: " . $_SERVER['REQUEST_METHOD'] . "\n";
echo "ContentLength: " . $_SERVER['CONTENT_LENGTH'] . "\n";
echo "BodyLen: " . strlen($body) . "\n";
echo "Body: " . $body . "\n";
