add_sprite("/cd/png/Erika.png", "Erika", 120, 220, 270, 480, 0,1)
show_sprite("Erika", 0, 0)
wait(1000)
-- Mostrar varias líneas con autoavance cada 2 segundos
show_text("Marisa", {"No pensé que volvería aquí...", "Y sin embargo, estoy de vuelta."}, true, 0)
play_sound("/rd/pasos.wav")
-- Mostrar varias líneas con autoavance cada 2 segundos
show_text("Marisa", {"No pensé que volvería aquí...", "Y sin embargo, estoy de vuelta."}, true, 0)
lua_finish()