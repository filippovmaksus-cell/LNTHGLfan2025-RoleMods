#include "ApiService.h"
#include <QUrlQuery>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDebug>
#include <QTimer>

ApiService::ApiService(QObject *parent) 
    : QObject(parent), m_apiUrl("http://localhost:8080/api/mods") {
    m_networkManager = new QNetworkAccessManager(this);
}

ApiService::~ApiService() {
    delete m_networkManager;
}

void ApiService::setApiUrl(const QString& url) {
    m_apiUrl = url;
}

QString ApiService::apiUrl() const {
    return m_apiUrl;
}

void ApiService::fetchMods(const QString& category, const QString& sortBy, int page, int perPage, const QString& searchQuery) {
    // Construct the endpoint URL with query arguments
    QUrl url(m_apiUrl);
    QUrlQuery query;
    query.addQueryItem("category", category);
    query.addQueryItem("sort", sortBy);
    query.addQueryItem("page", QString::number(page));
    query.addQueryItem("perPage", QString::number(perPage));
    if (!searchQuery.isEmpty()) {
        query.addQueryItem("search", searchQuery);
    }
    url.setQuery(query);

    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    // We start the network call
    QNetworkReply* reply = m_networkManager->get(request);
    
    // Connect replies to parsing slot
    connect(reply, &QNetworkReply::finished, this, [this, reply, category, sortBy, page, perPage, searchQuery]() {
        // If it fails (e.g. no internet/server running locally), gracefully load mock data to display
        if (reply->error() != QNetworkReply::NoError) {
            // Emulate slight network latency for visual feedback
            QTimer::singleShot(250, this, [this, category, sortBy, page, perPage, searchQuery]() {
                QList<ApiMod> mockList = getMockMods(category, sortBy, searchQuery);
                
                // Pagination slice simulation
                int totalCount = mockList.size();
                int startIndex = (page - 1) * perPage;
                
                QList<ApiMod> pagedList;
                for (int i = startIndex; i < startIndex + perPage && i < totalCount; ++i) {
                    pagedList.append(mockList[i]);
                }
                
                emit modsFetched(pagedList, totalCount, page);
            });
        } else {
            onNetworkReply(reply);
        }
        reply->deleteLater();
    });
}

void ApiService::onNetworkReply(QNetworkReply* reply) {
    QByteArray response = reply->readAll();
    QJsonDocument doc = QJsonDocument::fromJson(response);
    
    if (doc.isNull() || !doc.isObject()) {
        emit fetchError("Failed to parse JSON response from the server API.");
        return;
    }

    QJsonObject root = doc.object();
    int totalCount = root.value("totalCount").toInt(0);
    int currentPage = root.value("page").toInt(1);
    QJsonArray array = root.value("mods").toArray();

    QList<ApiMod> list;
    for (const QJsonValue& val : array) {
        if (!val.isObject()) continue;
        QJsonObject obj = val.toObject();
        
        ApiMod mod;
        mod.id = obj.value("id").toString();
        mod.title = obj.value("title").toString();
        mod.submitter = obj.value("submitter").toString();
        mod.submitterAvatar = obj.value("submitterAvatar").toString();
        mod.downloads = obj.value("downloads").toInt(0);
        mod.likes = obj.value("likes").toInt(0);
        mod.views = obj.value("views").toInt(0);
        mod.category = obj.value("category").toString();
        mod.addedTimeAgo = obj.value("addedTime").toString();
        mod.description = obj.value("description").toString();
        mod.thumbnailUrl = obj.value("thumbnailUrl").toString();
        mod.homePageUrl = obj.value("homePageUrl").toString();
        mod.downloadUrl = obj.value("downloadUrl").toString();
        
        list.append(mod);
    }

    emit modsFetched(list, totalCount, currentPage);
}

QList<ApiMod> ApiService::getMockMods(const QString& category, const QString& sortBy, const QString& searchQuery) {
    QList<ApiMod> allMods = {
        {
            "m1", "Roleplay 2.4 MegaPack", "SpeedrunnerX", "",
            4891, 142, 9840, "2.4 Mods", "Added 5 hours ago",
            "This megapack integrates all default roleplaying structures, customized map files, and script fixes specifically optimized for version 2.4.",
            "assets/logo.png", "https://github.com/lnthglfan2025/roleplay-megapack", "mock://megapack.sb3"
        },
        {
            "m2", "Enhanced Avatar Customizer", "ScratchCoder", "",
            2140, 89, 4120, "Mods", "Added 7 hours ago",
            "Adds 50+ new customization options to character avatars, allowing users to save custom outfits and color presets.",
            "", "https://github.com/lnthglfan2025/avatar-customizer", "mock://avatar.sb3"
        },
        {
            "m3", "Custom Audio Pack v2", "SoundDesignPro", "",
            912, 33, 1950, "Misc", "Added 12 hours ago",
            "Overhauls the ambient background scores and replaces general character noises with professional voice tracks.",
            "", "https://github.com/lnthglfan2025/audio-pack", "mock://audio.sb3"
        },
        {
            "m4", "LNTHGLfan2025 Roleplay+ Expansion", "RoleplayerMaster", "",
            8204, 311, 15400, "Mods", "Added 2 days ago",
            "An extensive modpack adding new roles (Police, Hacker, Firefighter), advanced script logic, and improved UI overlays.",
            "", "https://github.com/lnthglfan2025/roleplay-plus", "mock://plus.sb3"
        },
        {
            "m5", "Visual Overhaul & Lighting Fix", "RendererPro", "",
            1350, 42, 2800, "Misc", "Added 4 days ago",
            "Implements custom shaders and lighting rendering blocks to make maps look cleaner and reduce layout stuttering.",
            "", "https://github.com/lnthglfan2025/renderer-fix", "mock://shaders.sb3"
        },
        {
            "m6", "Multiplayer Server Connector", "DevNet", "",
            540, 19, 1100, "Mods", "Added 1 week ago",
            "A beta script connection framework providing shared data channels so multiple clients can sync scratch variables.",
            "", "https://github.com/lnthglfan2025/mp-server", "mock://multiplayer.sb3"
        }
    };

    QList<ApiMod> filtered;
    for (const ApiMod& mod : allMods) {
        // Filter by Category
        if (category != "All" && mod.category != category) {
            continue;
        }

        // Filter by SearchQuery
        if (!searchQuery.isEmpty()) {
            if (!mod.title.contains(searchQuery, Qt::CaseInsensitive) &&
                !mod.description.contains(searchQuery, Qt::CaseInsensitive) &&
                !mod.submitter.contains(searchQuery, Qt::CaseInsensitive)) {
                continue;
            }
        }

        filtered.append(mod);
    }

    // Sort simulation
    if (sortBy == "Popular" || sortBy == "Downloads") {
        std::sort(filtered.begin(), filtered.end(), [](const ApiMod& a, const ApiMod& b) {
            return a.downloads > b.downloads;
        });
    } else if (sortBy == "Likes") {
        std::sort(filtered.begin(), filtered.end(), [](const ApiMod& a, const ApiMod& b) {
            return a.likes > b.likes;
        });
    }

    return filtered;
}
