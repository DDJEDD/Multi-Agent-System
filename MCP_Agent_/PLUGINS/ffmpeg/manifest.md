{
  "plugin_name": "ffmpeg",
  "exec": "python",
  "args": ["ffmpeg_plugin.py"],
  "timeout_ms": 3600000,
  "version": "1.1.0",
  "description": "Студийный плагин: сборка ролика, правка фото и проверка медиафайлов через ffmpeg",
  "functions": [
    {
      "name": "renderVideo",
      "description": "Собирает видео по JSON-проекту (clips, voice, music, subtitles, accents, transition) и сохраняет mp4",
      "handler_type": "ffmpeg_render"
    },
    {
      "name": "editPhoto",
      "description": "Правит фото: кадр, поворот, цвет, размер и надпись. Сохраняет новый файл и возвращает путь",
      "handler_type": "ffmpeg_photo"
    },
    {
      "name": "probeMedia",
      "description": "Читает тип, длительность и наличие звука у фото, видео или аудиофайла",
      "handler_type": "ffmpeg_probe"
    }
  ]
}
