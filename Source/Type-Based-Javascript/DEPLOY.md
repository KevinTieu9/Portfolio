Type-Based on Cloudflare Pages

This folder is static. No PHP. Guest play, Adaptive, dictionary, and
browser stats work as-is. Sign-in stores the name in the browser only.

1. In Cloudflare, open Workers and Pages, then Create, then Pages.
2. Upload this folder, or connect the GitHub repo and set the output
   directory to the folder root. Build command: none.
3. After the first deploy, open Custom domains and add your domain.
4. Put MP3 files in Assets/audio/easy, medium, and hard.
   Then put those file names in songs/easy.json, songs/medium.json,
   and songs/hard.json.
5. Redeploy. Open the domain. The menu is index.html.
