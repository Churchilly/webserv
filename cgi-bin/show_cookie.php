<?php
echo "Content-type: text/plain\r\n\r\n";
echo "visit count: " . ($_SERVER['VISIT_COUNT'] ?? '<none>') . "\n";
