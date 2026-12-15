#include "ui/preview/ModelRenderWidget.h"

ModelRenderWidget::ModelRenderWidget(QWidget *parent)
: QtOpenGLViewer(parent)
{
    setIs3D(true);
}

void
ModelRenderWidget::initializeGL()
{
    QSurfaceFormat format;
    format.setMajorVersion(4);
    format.setMinorVersion(5);
    format.setProfile( QSurfaceFormat::CompatibilityProfile );
    format.setRenderableType( QSurfaceFormat::OpenGL );

    m_openGLContext = new QOpenGLContext();
    m_openGLContext->setFormat( format );
    if (!m_openGLContext->create())
    {
        WarframeExporter::Logger::getInstance().error("Failed to initialize OpenGL Context");
        return;
    }

    if (!initializeOpenGLFunctions())
    {
        WarframeExporter::Logger::getInstance().error("Failed to initialize openGL");
        return;
    }

    loadShaders();
    loadModel();
    loadUniforms();
}

void
ModelRenderWidget::drawScene()
{
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    drawAxes();

    glEnable(GL_DEPTH_TEST);
    glClear(GL_DEPTH_BUFFER_BIT);

    updateUniform();

    glUseProgram(m_shaderProgram);

    glBindVertexArray(m_glVertexArray);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_glElementBufferObject);
    glDrawElements(GL_TRIANGLES, m_indexCount, GL_UNSIGNED_SHORT, 0);

    glBindVertexArray(0);
    glUseProgram(0);
}

void
ModelRenderWidget::loadModel(const WarframeExporter::Model::ModelBodyExternal& modelExternal, const WarframeExporter::Model::ModelBodyInternal& modelInternal, const WarframeExporter::Model::ModelHeaderInternal headerInternal)
{
    makeCurrent();


    glBindVertexArray(m_glVertexArray);
    glBindBuffer(GL_ARRAY_BUFFER, m_glVertexBufferObject);

    size_t combinedVertSize = (sizeof(float) * 3) + 3 + sizeof(uint8_t) * 4;
    std::vector<unsigned char> buf(combinedVertSize * modelInternal.positions.size());

    constexpr uint32_t all1 = 0xFFFFFFFF;
    for (size_t i = 0; i < modelInternal.positions.size(); i++)
    {
        size_t bufPtr = i * combinedVertSize;

        memcpy(&buf[0] + bufPtr, &modelInternal.positions[i][0], sizeof(float) * 3);
        bufPtr += sizeof(float) * 3;

        memcpy(&buf[0] + bufPtr, &all1, 3);
        bufPtr += 3;

        if (i < modelExternal.normals.size()) {
            memcpy(&buf[0] + bufPtr, &modelExternal.normals[i][0], sizeof(uint8_t) * 4);
        } else {
            uint8_t defaultNormal[4] = {128, 128, 255, 0};
            memcpy(&buf[0] + bufPtr, defaultNormal, sizeof(uint8_t) * 4);
        }
    }

    glBufferData(GL_ARRAY_BUFFER, combinedVertSize * modelInternal.positions.size(), buf.data(), GL_STATIC_DRAW);

    // Buffer indices
    // Calculate index count
    m_indexCount = 0;
    for (const WarframeExporter::Model::MeshInfoInternal& meshInfo : headerInternal.meshInfos)
        m_indexCount += meshInfo.faceLODCounts[0];

    // Copy indices into separate buffer
    size_t indexCursor = 0;
    std::vector<uint16_t> indices(m_indexCount);
    for (const WarframeExporter::Model::MeshInfoInternal& meshInfo : headerInternal.meshInfos)
    {
        memcpy(indices.data() + indexCursor, modelInternal.indices.data() + meshInfo.faceLODOffsets[0], meshInfo.faceLODCounts[0] * sizeof(uint16_t));
        indexCursor += meshInfo.faceLODCounts[0];
    }

    // OpenGL Buffer indices
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_glElementBufferObject);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(uint16_t) * m_indexCount, indices.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, combinedVertSize, (void*)0);
    glVertexAttribPointer(1, 3, GL_UNSIGNED_BYTE, GL_TRUE, combinedVertSize, (void*)(sizeof(float) * 3));
    glVertexAttribIPointer(2, 4, GL_UNSIGNED_BYTE, combinedVertSize, (void*)(sizeof(float) * 3 + 3));

    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);
    glEnableVertexAttribArray(2);

    paintGL();
}

void
ModelRenderWidget::loadShaders()
{
    const char* shaderCode = R"""(#version 420 core
    in vec3 inCol;
    in vec3 Normal;
    out vec4 FragColor;

    float lightAmount(vec3 N, vec3 dir, float wrap)
    {
        return clamp((dot(N, dir) + wrap) / ((wrap + 1.0) * (wrap + 1.0)), 0.0, 1.0);
    }

    void main()
    {
        vec3 N = normalize(Normal);
        if (!gl_FrontFacing)
            N = -N;

        float key  = lightAmount(N, vec3(-1.0,  0.0,  0.5), 0.20);
        float side = lightAmount(N, vec3( 1.0,  0.0, 0.0), 0.28);

        float ambient = 0.017;
        float light = key * 0.72 + side * 0.17 + ambient;

        vec3 baseColor = inCol * 0.8;

        FragColor = vec4(pow(light * baseColor, vec3(1.0 / 2.2)), 1.0);
    })""";

    const char* vertexShaderCode = R"""(#version 420 core
    layout (location = 0) in vec3 aPos;
    layout (location = 1) in vec3 aCol;
    layout (location = 2) in uvec4 aNormal;

    out vec3 inCol;
    out vec3 Normal;

    layout(std140, binding = 0) uniform MatrixBlock
    {
        mat4 projection;
        mat4 modelview;
    };

    vec3 fixNormal(uvec4 badNormal)
    {
        float Nx = float(badNormal.x) / 255.0;
        float Ny = float(badNormal.y) / 255.0;
        float Nz = float(badNormal.z) / 255.0;

        float r3x = Nz * 255.0;
        float r3y = Ny * 15.9375;

        float r1w = fract(r3y);
        float r4y = r1w * 4096.0 + r3x;

        r1w = floor(r3y);
        float r4x = Nx * 4080.0 + r1w;

        vec2 r3xy = vec2(r4x, r4y) * 0.000488519785 - 1.0;
        r3xy = clamp(r3xy, vec2(-1.0), vec2(1.0));

        float r4z = (1.0 - abs(r3xy.x)) - abs(r3xy.y);

        float t = max(0.0, -r4z);

        float corrX = (r3xy.x >= 0.0) ? -t : t;
        float corrY = (r3xy.y >= 0.0) ? -t : t;

        vec3 r4;
        r4.x = r3xy.x + corrX;
        r4.y = r3xy.y + corrY;
        r4.z = r4z;

        vec3 n = r4 * inversesqrt(dot(r4, r4));
        return n;
    }

    void main()
    {
        inCol = aCol;
        vec3 correctNormal = fixNormal(aNormal);
        Normal = mat3(modelview) * correctNormal;
        gl_Position = projection * modelview * vec4(aPos, 1.0);
    })""";
    unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderCode, NULL);
    glCompileShader(vertexShader);

    unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &shaderCode, NULL);
    glCompileShader(fragmentShader);

    m_shaderProgram = glCreateProgram();
    glAttachShader(m_shaderProgram, vertexShader);
    glAttachShader(m_shaderProgram, fragmentShader);
    glLinkProgram(m_shaderProgram);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

}

void
ModelRenderWidget::loadModel()
{
    glGenVertexArrays(1, &m_glVertexArray);
    glGenBuffers(1, &m_glVertexBufferObject);
    glGenBuffers(1, &m_glElementBufferObject);
}

void
ModelRenderWidget::loadUniforms()
{
    GLuint blockIndex = glGetUniformBlockIndex(m_shaderProgram, "MatrixBlock");
    glUniformBlockBinding(m_shaderProgram, blockIndex, 0);

    glGenBuffers(1, &m_uniformBufferObject);

    glBindBuffer(GL_UNIFORM_BUFFER, m_uniformBufferObject);
    glBufferData(GL_UNIFORM_BUFFER, 2 * sizeof(glm::mat4), NULL, GL_STATIC_DRAW);
    glBindBuffer(GL_UNIFORM_BUFFER, 0);

    glBindBufferRange(GL_UNIFORM_BUFFER, 0, m_uniformBufferObject, 0, 2 * sizeof(glm::mat4));
}

void
ModelRenderWidget::updateUniform()
{
    float projection[16];
    float modelview[16];
    glGetFloatv(GL_PROJECTION_MATRIX, projection);
    glGetFloatv(GL_MODELVIEW_MATRIX, modelview);

    glBindBuffer(GL_UNIFORM_BUFFER, m_uniformBufferObject);
    glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(glm::mat4), projection);
    glBufferSubData(GL_UNIFORM_BUFFER, sizeof(glm::mat4), sizeof(glm::mat4), modelview);
}
