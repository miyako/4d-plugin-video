// Opens the player. Several windows can play at the same time.
var $window : Integer
$window:=Open form window("Player"; Plain form window; Horizontally centered; Vertically centered)
DIALOG("Player"; cs.PlayerForm.new())
CLOSE WINDOW($window)
