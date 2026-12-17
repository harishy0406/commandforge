#include "commandforge/config/config.hpp"
#include <cstdlib>
#include <unordered_map>

namespace commandforge {

static std::string getEnvOrDefault(const char* name, const std::string& defaultValue) {
    const char* val = std::getenv(name);
    return (val && *val) ? std::string(val) : defaultValue;
}

static int getEnvIntOrDefault(const char* name, int defaultValue) {
    const char* val = std::getenv(name);
    if (val && *val) {
        try {
            return std::stoi(val);
        } catch (...) {
            return defaultValue;
        }
    }
    return defaultValue;
}

static bool getEnvBoolOrDefault(const char* name, bool defaultValue) {
    const char* val = std::getenv(name);
    if (val && *val) {
        std::string s(val);
        return s == "true" || s == "1" || s == "yes" || s == "TRUE";
    }
    return defaultValue;
}

std::vector<AIProviderPreset> getAIProviderPresets() {
    return {
        {
            "gemini",
            "Google Gemini (Free Tier)",
            "https://generativelanguage.googleapis.com/v1beta/openai/chat/completions",
            "gemini-2.0-flash",
            {"gemini-2.0-flash", "gemini-1.5-flash", "gemini-1.5-pro"},
            true,
            "Fast, capable Google Gemini models with high free rate limits via Google AI Studio.",
            "Get free key from aistudio.google.com"
        },
        {
            "openrouter",
            "OpenRouter (Free Catalog)",
            "https://openrouter.ai/api/v1/chat/completions",
            "google/gemini-2.0-flash-exp:free",
            {
                "google/gemini-2.0-flash-exp:free",
                "meta-llama/llama-3.3-70b-instruct:free",
                "deepseek/deepseek-r1:free",
                "mistralai/mistral-7b-instruct:free",
                "qwen/qwen-2.5-coder-32b-instruct:free"
            },
            true,
            "Access leading open-weights models tagged with ':free' with a single OpenRouter key.",
            "Get free key from openrouter.ai"
        },
        {
            "nvidia",
            "NVIDIA NIM (Free Credits)",
            "https://integrate.api.nvidia.com/v1/chat/completions",
            "meta/llama-3.3-70b-instruct",
            {
                "meta/llama-3.3-70b-instruct",
                "mistralai/mistral-large-2-instruct",
                "nvidia/llama-3.1-nemotron-70b-instruct",
                "deepseek-ai/deepseek-r1"
            },
            true,
            "High-throughput NVIDIA inference microservices with developer free tier credits.",
            "Get free inference key from build.nvidia.com"
        },
        {
            "ollama",
            "Ollama (Local / Zero Key Required)",
            "http://localhost:11434/v1/chat/completions",
            "llama3.2",
            {
                "llama3.2",
                "codellama",
                "deepseek-coder",
                "qwen2.5-coder",
                "mistral",
                "llama3.1"
            },
            false,
            "Run open LLMs locally on your own machine. 100% private, offline, and free.",
            "No API key needed. Run 'ollama run <model>' locally."
        },
        {
            "groq",
            "Groq Cloud (Fast Free Tier)",
            "https://api.groq.com/openai/v1/chat/completions",
            "llama-3.3-70b-versatile",
            {"llama-3.3-70b-versatile", "llama-3.1-8b-instant", "mixtral-8x7b-32768"},
            true,
            "Ultra-low latency LPU inference with generous free daily limits.",
            "Get free key from console.groq.com"
        },
        {
            "custom",
            "Custom OpenAI-Compatible (LM Studio / vLLM)",
            "http://localhost:1234/v1/chat/completions",
            "local-model",
            {"local-model"},
            false,
            "Connect to any local or remote OpenAI-compatible server (LM Studio, LocalAI, vLLM).",
            "Optional API key depending on your server."
        },
        {
            "mock",
            "Mock Engine (Offline Heuristics)",
            "",
            "mock-rules-v1",
            {"mock-rules-v1"},
            false,
            "Zero dependencies, zero network requests, instant offline command generation.",
            "No key required."
        }
    };
}

ServerConfig ServerConfig::loadFromEnv() {
    ServerConfig cfg;
    cfg.host = getEnvOrDefault("COMMANDFORGE_HOST", "0.0.0.0");
    cfg.port = getEnvIntOrDefault("COMMANDFORGE_PORT", 8080);
    cfg.db_path = getEnvOrDefault("COMMANDFORGE_DB_PATH", "commandforge.db");
    cfg.log_level = getEnvOrDefault("COMMANDFORGE_LOG_LEVEL", "info");

    cfg.ai_provider = getEnvOrDefault("COMMANDFORGE_AI_PROVIDER", "mock");

    // Check specific provider key fallbacks
    std::string key = getEnvOrDefault("COMMANDFORGE_AI_API_KEY", "");
    if (key.empty()) {
        static const std::unordered_map<std::string, std::string> kProviderKeyEnv = {
            {"gemini", "GEMINI_API_KEY"},
            {"openrouter", "OPENROUTER_API_KEY"},
            {"nvidia", "NVIDIA_API_KEY"},
            {"groq", "GROQ_API_KEY"},
            {"openai", "OPENAI_API_KEY"}
        };
        auto it = kProviderKeyEnv.find(cfg.ai_provider);
        if (it != kProviderKeyEnv.end()) {
            key = getEnvOrDefault(it->second.c_str(), "");
        }
    }
    cfg.ai_api_key = key;

    // Apply provider preset defaults for URL and model if not explicitly overridden
    applyProviderDefaults(cfg);

    cfg.execution_adapter = getEnvOrDefault("COMMANDFORGE_EXECUTION_ADAPTER", "docker");
    cfg.docker_image = getEnvOrDefault("COMMANDFORGE_DOCKER_IMAGE", "commandforge-sandbox:latest");
    cfg.execution_timeout_seconds = getEnvIntOrDefault("COMMANDFORGE_EXECUTION_TIMEOUT_SECONDS", 10);
    cfg.max_output_bytes = getEnvIntOrDefault("COMMANDFORGE_MAX_OUTPUT_BYTES", 65536);
    cfg.isolation_network_enabled = getEnvBoolOrDefault("COMMANDFORGE_ISOLATION_NETWORK_ENABLED", false);
    cfg.workspace_dir = getEnvOrDefault("COMMANDFORGE_WORKSPACE_DIR", "/tmp/commandforge_sandbox");
    cfg.history_retention_days = getEnvIntOrDefault("COMMANDFORGE_HISTORY_RETENTION_DAYS", 30);
    cfg.monitoring_interval_ms = getEnvIntOrDefault("COMMANDFORGE_MONITORING_INTERVAL_MS", 3000);

    return cfg;
}

static void applyProviderDefaults(ServerConfig& cfg) {
    const auto& presets = getAIProviderPresets();
    const AIProviderPreset* preset = nullptr;
    for (const auto& p : presets) {
        if (p.id == cfg.ai_provider) {
            preset = &p;
            break;
        }
    }
    if (preset) {
        cfg.ai_api_url = getEnvOrDefault("COMMANDFORGE_AI_API_URL", preset->default_url);
        cfg.ai_model = getEnvOrDefault("COMMANDFORGE_AI_MODEL", preset->default_model);
    } else {
        // Fallback for unknown/custom providers
        cfg.ai_api_url = getEnvOrDefault("COMMANDFORGE_AI_API_URL", "https://api.openai.com/v1/chat/completions");
        cfg.ai_model = getEnvOrDefault("COMMANDFORGE_AI_MODEL", "gpt-4o-mini");
    }
}

} // namespace commandforge
