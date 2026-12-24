# Chat Levels (Geode, GD 2.2091)

This is SOURCE CODE. Build it once to get the .geode file.

## 1. Free API key
1. Open console.cloud.google.com and create a project.
2. APIs & Services > Library > "YouTube Data API v3" > Enable.
3. APIs & Services > Credentials > Create credentials > API key.
4. Edit the key and restrict it to YouTube Data API v3.
Never show the key on stream.

## 2. Build (no programs needed: GitHub)
1. Unzip. Make a new repository on github.com.
2. Upload everything inside the chat-levels folder, including .github
   (if .github is hidden or skipped: Add file > Create new file, name it
   .github/workflows/build.yml and paste the contents in).
3. Open Actions > Build Geode Mod > Run workflow.
4. When it is green, download "Build Output" and unzip it: finxgd.chat-levels.geode

Local build instead: install the Geode CLI and SDK, then run `geode build` here.

## 3. Install
1. Install Geode from geode-sdk.org and update Geometry Dash to 2.2091.
2. Windows: GD > Geode button > open the mods folder (or
   <GD folder>\geode\mods) and put the .geode file there.
   Android: import it from the Geode menu, or copy it into the Geode mods folder.
3. Restart GD.

## 4. Use
1. Start your YouTube stream and copy its link.
2. Main menu > Chat > Settings: paste the API key and stream link (off stream!), then save.
3. Press Start. Chat keeps being read while you play.
4. Viewers type 123456789 or 123,456,789.
5. Play opens the level's page: press View, then Play. No copying.
6. X removes one level, Clear removes all, < > changes page, Stop stops reading.

Settings: check interval, and "Only accept !lvl messages" (e.g. !lvl 123,456,789).
A removed level is not added again until you restart the game.
Any 5-10 digit number counts as an ID unless !lvl is on.

## Quota
The free quota is 10,000 units per day. Reading chat is the main cost, so raise the
check interval for long streams and watch usage in Google Cloud > Quotas.
