"""isowx.apply — yazma/silme/düzenleme algoritmaları (uygulama katmanı).

Bu modüller doğrudan sistemde değişiklik YAPMAZ; uygulanabilir betikler
(.reg, .ps1, hosts) üretir. Betikler kullanıcı tarafından gözden geçirilip
çalıştırılır — 'bak sonra uygula' ilkesi.
"""
from . import harden, kill_switch, debloat, update_block  # noqa: F401
