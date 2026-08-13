#ifndef SKYFIRE_DB_EDITOR_SINGLE_ROW_EDITOR_PAGE_H
#define SKYFIRE_DB_EDITOR_SINGLE_ROW_EDITOR_PAGE_H

#include "core/FieldDefinition.h"
#include "core/DatabaseConnection.h"
#include "core/EntityContextKind.h"
#include "ui/editors/EditorPage.h"

#include <QGridLayout>
#include <QMap>
#include <QVector>

class QComboBox;
class QFormLayout;
class QGroupBox;
class QLabel;
class QLineEdit;
class QScrollArea;
class QSpinBox;
class QDoubleSpinBox;
class QTabWidget;
class QWidget;
class SmartScriptsEditorWidget;

class SingleRowEditorPage : public EditorPage
{
    Q_OBJECT

public:
    SingleRowEditorPage(
        DatabaseConnection* connection,
        SqlOutputWidget* sqlOutput,
        const QString& tableName,
        const QString& idColumn,
        const QVector<FieldDefinition>& fields,
        QWidget* parent = nullptr,
        int embeddedSmartAiSourceType = -1,
        EntityContextKind entityContextKind = EntityContextKind::None);

    [[nodiscard]] EntityContextKind sharedEntityContextKind() const override { return _entityContextKind; }
    [[nodiscard]] QString currentSharedEntityEntry() const override;

    [[nodiscard]] bool hasUnsavedChanges() const override;

public slots:
    void searchById();
    void openBrowseDialog();
    void createNewEntity();
    void reload() override;
    void applyNavigationContext(const QVariantMap& context) override;

protected:
    [[nodiscard]] virtual QString searchDialogTitle() const;
    [[nodiscard]] virtual QString searchPrompt() const;
    [[nodiscard]] virtual QString searchSql(const QString& filter) const;
    virtual void onEntityLoaded(const DatabaseRow& row);

    void setCurrentRow(const DatabaseRow& row, bool isNewEntity);
    void refreshGeneratedSql();
    virtual void loadEntityById(const QString& id);
    [[nodiscard]] DatabaseRow collectCurrentRow() const;
    void refreshRelatedLinks();
    void refreshCombinedSql();

    [[nodiscard]] const QString& tableName() const { return _tableName; }
    [[nodiscard]] const QString& idColumn() const { return _idColumn; }
    [[nodiscard]] const QVector<FieldDefinition>& fields() const { return _fields; }

private slots:
    void onFieldEdited();

private:
    void buildForm();
    void clearForm();
    void connectEditor(QWidget* editor, const FieldDefinition& field);
    [[nodiscard]] QWidget* createOptionEditor(const FieldDefinition& field);
    [[nodiscard]] QWidget* createEditorForField(const FieldDefinition& field);
    void setEditorValue(QWidget* editor, const FieldDefinition& field, const QVariant& value);
    [[nodiscard]] QVariant editorValue(QWidget* editor, const FieldDefinition& field) const;
    void refreshEntityPreview(const QString& fieldName);
    void refreshAllEntityPreviews();

    QString _tableName;
    QString _idColumn;
    QVector<FieldDefinition> _fields;
    DatabaseRow _originalRow;
    DatabaseRow _currentRow;
    bool _isNewEntity = false;
    bool _loadingRow = false;
    EntityContextKind _entityContextKind = EntityContextKind::None;
    QLineEdit* _searchInput = nullptr;
    QWidget* _relatedLinksHost = nullptr;
    QGridLayout* _relatedLinksLayout = nullptr;
    QTabWidget* _tabs = nullptr;
    SmartScriptsEditorWidget* _smartAiWidget = nullptr;
    QScrollArea* _scrollArea = nullptr;
    QMap<QString, QWidget*> _editors;
    QMap<QString, QLabel*> _previewLabels;
    QMap<QString, QGroupBox*> _groups;
    QMap<QString, QFormLayout*> _groupLayouts;
};

#endif
