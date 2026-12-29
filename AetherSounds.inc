// The Aether's own sounds and music. The files belong to The Aether Team, so none come with the mod: whoever has
// them can put them in sounds/ under the names below. Without a file the game's sound in the table plays.
struct Voice
{
    const char *name, *file;
    const SoundEvent* const* instead;
    float pitch; // of the game's sound
    const SoundEvent *event, *own;
};
enum { BUNNY_HURT_SOUND, BUNNY_DEATH_SOUND, BUNNY_LIFT_SOUND, MOA_SAY_SOUND, MOA_HURT_SOUND, MOA_DEATH_SOUND, SLIDER_AWAKE_SOUND,
       SLIDER_MOVE_SOUND, SLIDER_HIT_SOUND, SLIDER_DEATH_SOUND, VOICES };
Voice s_voices[VOICES] = {
    {"aerbunny.hurt", "entity/aerbunny/hurt.ogg", (const SoundEvent* const*)&SoundEvents::RABBIT_HURT, 1.0f},
    {"aerbunny.death", "entity/aerbunny/death.ogg", (const SoundEvent* const*)&SoundEvents::RABBIT_DEATH, 1.0f},
    {"aerbunny.lift", "entity/aerbunny/lift.ogg", (const SoundEvent* const*)&SoundEvents::RABBIT_JUMP, 1.0f},
    {"moa.say", "entity/moa/say.ogg", (const SoundEvent* const*)&SoundEvents::CHICKEN_AMBIENT, 0.6f}, // a deep chicken
    {"moa.hurt", "entity/moa/say.ogg", (const SoundEvent* const*)&SoundEvents::CHICKEN_HURT, 0.6f},
    {"moa.death", "entity/moa/say.ogg", (const SoundEvent* const*)&SoundEvents::CHICKEN_DEATH, 0.6f},
    {"slider.awaken", "entity/slider/awaken.ogg", (const SoundEvent* const*)&SoundEvents::ELDER_GUARDIAN_CURSE, 1.0f},
    {"slider.move", "entity/slider/move.ogg", (const SoundEvent* const*)&SoundEvents::PISTON_EXTEND, 1.0f},
    {"slider.collide", "entity/slider/collide.ogg", (const SoundEvent* const*)&SoundEvents::IRONGOLEM_ATTACK, 1.0f},
    {"slider.death", "entity/slider/death.ogg", (const SoundEvent* const*)&SoundEvents::GENERIC_EXPLODE, 1.0f},
};
std::string s_soundFolder;
std::vector<std::string> s_songs;

bool Exists(const std::string& path)
{
    FILE* file = fopen(path.c_str(), "rb");
    if (file != 0)
        fclose(file);
    return file != 0;
}

void RegisterSounds(const PcNativeRegister* reg)
{
    s_soundFolder = std::string(reg->modDirectory) + "/sounds/";
    // Sounds go over the network by number: these are the same with and without the files.
    for (int i = 0; i < VOICES; ++i)
    {
        const std::string name = std::string("aether:") + s_voices[i].name;
        s_voices[i].event = SoundEvents::PcRegisterSound(new SoundEvent(std::wstring(name.begin(), name.end()), 16.0f));
    }
    const int next = SoundEvents::nextSoundEventId;
    for (int i = 0; i < VOICES; ++i)
        if (Exists(s_soundFolder + s_voices[i].file))
            s_voices[i].own = static_cast<const SoundEvent*>(reg->addSound((std::string("own.") + s_voices[i].name).c_str(), s_voices[i].file, 0.0f));
    SoundEvents::nextSoundEventId = next; // those are only for this game, so they take no numbers from other mods
    for (int i = 1; i <= 4; ++i)
    {
        const std::string song = s_soundFolder + "music/aether" + char('0' + i) + ".ogg";
        if (Exists(song))
            s_songs.push_back(song);
    }
}

void (*s_play)(SoundEngine*, const SoundEvent*, float, float, float, float, float, SoundInstance*);
void Play(SoundEngine* self, const SoundEvent* sound, float x, float y, float z, float volume, float pitch, SoundInstance* instance)
{
    for (int i = 0; sound != 0 && i < VOICES; ++i)
        if (sound == s_voices[i].event)
        {
            const Voice& voice = s_voices[i];
            if (voice.own == 0)
                pitch *= voice.pitch;
            sound = voice.own != 0 ? voice.own : *voice.instead;
#ifdef AETHER_TEST
            s_host->log((std::string("check heard ") + voice.name + (voice.own != 0 ? ", its own" : ", the game's")).c_str());
#endif
            break;
        }
    s_play(self, sound, x, y, z, volume, pitch, instance);
}

// The game picks music for the Nether and the End, and the Overworld's anywhere else.
extern "C" int stb_vorbis_decode_filename(const char* file, int* channels, int* rate, short** samples);
volatile bool s_inAether = false; // one of the players here is
bool s_aetherMusic = false;       // what is playing was picked for it

// The music player reads .wav but not .ogg. shortcut: one file, rewritten for each song, so two games run from the
// same folder would mix them up.
bool Unpack(const std::string& song, const std::string& to)
{
    int channels = 0, rate = 0;
    short* samples = 0;
    const int frames = stb_vorbis_decode_filename(song.c_str(), &channels, &rate, &samples);
    FILE* file = frames > 0 ? fopen(to.c_str(), "wb") : 0;
    bool ok = false;
    if (file != 0)
    {
        const unsigned int bytes = frames * channels * 2;
        unsigned int head[] = {0x46464952, 36 + bytes, 0x45564157, 0x20746d66, 16, 1u | channels << 16, (unsigned int)rate,
                                     (unsigned int)rate * channels * 2, channels * 2u | 16 << 16, 0x61746164, bytes};
        for (size_t i = 0; i < sizeof(head) / sizeof(head[0]); ++i)
            head[i] = __builtin_bswap32(head[i]); // the game's reader (MilesStream.cpp) still expects the Wii U's byte order
        ok = fwrite(head, sizeof(head), 1, file) == 1 && fwrite(samples, bytes, 1, file) == 1;
        ok = fclose(file) == 0 && ok;
    }
    free(samples);
    return ok;
}

// The game looks for every name in its own content.
const char MUSIC[] = "aether_music.wav";
std::string MusicFile() { return s_soundFolder + "music/playing.wav"; }
std::string (*s_resolvePath)(const char*);
std::string ResolvePath(const char* name) { return name != 0 && strcmp(name, MUSIC) == 0 ? MusicFile() : s_resolvePath(name); }

int (*s_openMusic)(void*);
int OpenMusic(void* engine) // on a thread of its own
{
    SoundEngine* self = static_cast<SoundEngine*>(engine);
    s_aetherMusic = s_inAether;
    if (s_aetherMusic && self->GetIsPlayingStreamingGameMusic())
    {
        static size_t last = 0;
        last = (last + 1 + (s_songs.size() > 1 ? rand() % (s_songs.size() - 1) : 0)) % s_songs.size(); // never the same twice
        if (Unpack(s_songs[last], MusicFile()))
        {
            strcpy(self->m_streamName, MUSIC);
            s_host->log(("music: " + s_songs[last]).c_str());
        }
    }
    return s_openMusic(engine);
}

void (*s_musicUpdate)(SoundEngine*);
void MusicUpdate(SoundEngine* self)
{
    bool here = false;
    for (int i = 0; !s_songs.empty() && i < 4; ++i)
    {
        const boost::shared_ptr<MultiplayerLocalPlayer> player = Minecraft::GetInstance()->mLocalPlayers[i];
        here = here || (player && player->mDimension == HOST_ID);
    }
    if (here && !s_inAether && self->m_musicDelay > 100)
        self->m_musicDelay = 100; // it would stay silent for minutes
    s_inAether = here;
    if (here != s_aetherMusic && self->m_streamState == SoundEngine::eMusicStreamState_Playing && self->GetIsPlayingStreamingGameMusic())
    {
        self->m_fadeOutTicks = 200;
        self->m_streamState = SoundEngine::eMusicStreamState_Stop;
        self->SetMusicID(self->GetMusicToPlay());
    }
    s_musicUpdate(self);
}
