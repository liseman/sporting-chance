"""Rebuild the four on-device fallbacks from the attributed photo catalog."""
from embed import header
from pathlib import Path
header([Path('media/'+k+'0.jpg') for k in ('fish','bike','kite','storm')],'photos')
