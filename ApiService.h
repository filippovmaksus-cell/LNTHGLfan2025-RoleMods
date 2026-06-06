#ifndef APISERVICE_H
#define APISERVICE_H

#include <QObject>
#include <QString>
#include <QStringList>
#include <QList>
#include <QNetworkAccessManager>
#include <QNetworkReply>

struct ApiMod {
    QString id;
    QString title;
    QString submitter;
    QString submitterAvatar; // Path or url
    int downloads;
    int likes;
    int views;
    QString category;
    QString addedTimeAgo;
    QString description;
    QString thumbnailUrl;
    QString homePageUrl;
    QString downloadUrl;
};

class ApiService : public QObject {
    Q_OBJECT
public:
    explicit ApiService(QObject *parent = nullptr);
    ~ApiService();

    // Configure the API endpoint
    void setApiUrl(const QString& url);
    QString apiUrl() const;

    // Triggers search/filtering and page navigation
    void fetchMods(const QString& category = "All", 
                   const QString& sortBy = "Recent", 
                   int page = 1, 
                   int perPage = 20, 
                   const QString& searchQuery = "");

signals:
    // Emitted when mods are fetched and parsed successfully
    void modsFetched(const QList<ApiMod>& mods, int totalCount, int currentPage);
    
    // Emitted if network fails or parsing errors occur
    void fetchError(const QString& error);

private slots:
    void onNetworkReply(QNetworkReply* reply);

private:
    QString m_apiUrl;
    QNetworkAccessManager* m_networkManager;
    
    // Fallback/Simulated offline list of mods to return if network API is unreachable 
    // or if the user configures a local file database
    QList<ApiMod> getMockMods(const QString& category, const QString& sortBy, const QString& searchQuery);
};

#endif // APISERVICE_H
