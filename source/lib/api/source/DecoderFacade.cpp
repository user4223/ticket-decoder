// SPDX-FileCopyrightText: (C) 2022 user4223 and (other) contributors to ticket-decoder <https://github.com/user4223/ticket-decoder>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "../include/DecoderFacade.h"

#include "lib/infrastructure/include/Context.h"
#include "lib/infrastructure/include/Logging.h"
#include "lib/infrastructure/include/DebugController.h"

#include "lib/utility/include/Base64.h"
#include "lib/utility/include/JsonBuilder.h"
#include "lib/utility/include/FileSystem.h"

#include "lib/input/api/include/LoadOptions.h"
#include "lib/input/api/include/Loader.h"

#include "lib/dip/include/PreProcessor.h"

#include "lib/detector/api/include/Detector.h"

#include "lib/decoder/api/include/Decoder.h"

#include "lib/interpreter/api/include/Interpreter.h"
#include "lib/interpreter/api/include/SignatureVerifier.h"
#include "lib/interpreter/api/include/CertificateProvider.h"

#include "lib/process/api/include/ExecutionPipe.h"
#include "lib/process/api/include/Convert.h"

namespace api
{
    class DecoderFacadeBuilder::Options
    {
    public:
        friend DecoderFacadeBuilder;

        std::optional<std::filesystem::path> uicPublicKeyXmlFile;
        std::optional<std::filesystem::path> vdvCertificateLdifFile;
        std::optional<std::filesystem::path> classifierFile;
        std::optional<std::function<void(input::api::InputElement const &)>> preProcessorResultVisitor;
        std::optional<std::function<void(detector::api::Result const &)>> detectorResultVisitor;
        std::optional<std::function<void(decoder::api::Result const &)>> decoderResultVisitor;
        std::optional<std::function<void(std::string const &)>> interpreterResultVisitor;

    private:
        std::optional<unsigned int> loadOptionDpi;
        std::optional<int> imageRotation;
        std::optional<unsigned int> imageScale;
        std::optional<std::string> imageSplitting;
        std::optional<unsigned int> imageFlipping;
        std::optional<detector::api::DetectorType> detectorType;
        std::optional<bool> pureBarcode;
        std::optional<bool> localBinarizer;
        std::optional<bool> failOnDecodingError;
        std::optional<bool> failOnInterpretationError;
        std::optional<int> jsonIndent;
        std::optional<bool> asynchronousLoad;

    public:
        unsigned int getLoadOptionDpi() const { return loadOptionDpi.value_or(input::api::LoadOptions::DEFAULT.dpi); }

        input::api::LoadOptions getLoadOptions() const { return {getLoadOptionDpi()}; }

        int getImageRotation() const { return imageRotation.value_or(dip::PreProcessorOptions::DEFAULT.rotationDegree); }

        unsigned int getImageScale() const { return imageScale.value_or(dip::PreProcessorOptions::DEFAULT.scalePercent); }

        std::string getImageSplit() const { return imageSplitting.value_or(dip::PreProcessorOptions::DEFAULT.splittingMode); }

        unsigned int getImageFlipping() const { return imageFlipping.value_or(dip::PreProcessorOptions::DEFAULT.flippingMode); }

        dip::PreProcessorOptions getPreProcessorOptions() const { return {getImageRotation(), getImageScale(), getImageSplit(), getImageFlipping()}; }

        detector::api::DetectorType getDetectorType() const { return detectorType.value_or(detector::api::DetectorType::NOP_DETECTOR); }

        detector::api::DetectorOptions getDetectorOptions() const
        {
            return classifierFile ? detector::api::DetectorOptions{*classifierFile} : detector::api::DetectorOptions{};
        }

        bool getPureBarcode() const
        {
            return pureBarcode.value_or(decoder::api::DecoderOptions::DEFAULT.pure);
        }

        bool getLocalBinarizer() const
        {
            return localBinarizer.value_or(decoder::api::DecoderOptions::DEFAULT.binarize);
        }

        decoder::api::DecoderOptions getDecoderOptions() const
        {
            return {getPureBarcode(), getLocalBinarizer()};
        }

        bool getFailOnDecodingError() const { return failOnDecodingError.value_or(false); }

        bool getFailOnInterpretationError() const { return failOnInterpretationError.value_or(false); }

        int getJsonIndent() const { return jsonIndent.value_or(3); }

        bool getAsynchronousLoad() const { return asynchronousLoad.value_or(false); }

        void visitPreProcessorResult(input::api::InputElement const &element) const
        {
            if (preProcessorResultVisitor)
            {
                (*preProcessorResultVisitor)(element);
            }
        };

        void visitDetectorResult(detector::api::Result const &result) const
        {
            if (detectorResultVisitor)
            {
                (*detectorResultVisitor)(result);
            }
        }

        void visitDecoderResult(decoder::api::Result const &result) const
        {
            if (decoderResultVisitor)
            {
                (*decoderResultVisitor)(result);
            }
        }

        void visitInterpreterResult(std::string const &result) const
        {
            if (interpreterResultVisitor)
            {
                (*interpreterResultVisitor)(result);
            }
        }
    };

    DecoderFacadeBuilder::DecoderFacadeBuilder(infrastructure::Context &c)
        : context(c),
          options(std::make_shared<Options>())
    {
    }

    DecoderFacadeBuilder &DecoderFacadeBuilder::withFailOnDecoderError(bool failOnDecodingError)
    {
        options->failOnDecodingError = std::make_optional(failOnDecodingError);
        return *this;
    }

    DecoderFacadeBuilder &DecoderFacadeBuilder::withFailOnInterpreterError(bool failOnInterpretationError)
    {
        options->failOnInterpretationError = std::make_optional(failOnInterpretationError);
        return *this;
    }

    DecoderFacadeBuilder &DecoderFacadeBuilder::withDpiOnLoad(int dpi)
    {
        options->loadOptionDpi = std::make_optional(dpi);
        return *this;
    }

    DecoderFacadeBuilder &DecoderFacadeBuilder::withDetector(detector::api::DetectorType type)
    {
        options->detectorType = std::make_optional(type);
        return *this;
    }

    DecoderFacadeBuilder &DecoderFacadeBuilder::withUicPublicKeyXmlFile(std::filesystem::path uicPublicKeyXmlFile)
    {
        options->uicPublicKeyXmlFile = std::make_optional(uicPublicKeyXmlFile);
        return *this;
    }

    DecoderFacadeBuilder &DecoderFacadeBuilder::withVdvCertificateLdifFile(std::filesystem::path vdvCertificateLdifFile)
    {
        options->vdvCertificateLdifFile = std::make_optional(vdvCertificateLdifFile);
        return *this;
    }

    DecoderFacadeBuilder &DecoderFacadeBuilder::withPureBarcode(bool pureBarcode)
    {
        options->pureBarcode = std::make_optional(pureBarcode);
        return *this;
    }

    DecoderFacadeBuilder &DecoderFacadeBuilder::withLocalBinarizer(bool localBinarizer)
    {
        options->localBinarizer = std::make_optional(localBinarizer);
        return *this;
    }

    DecoderFacadeBuilder &DecoderFacadeBuilder::withImageRotation(int rotation)
    {
        options->imageRotation = std::make_optional(rotation);
        return *this;
    }

    DecoderFacadeBuilder &DecoderFacadeBuilder::withImageScale(unsigned int scalePercent)
    {
        options->imageScale = std::make_optional(scalePercent);
        return *this;
    }

    DecoderFacadeBuilder &DecoderFacadeBuilder::withImageSplit(std::string split)
    {
        options->imageSplitting = std::make_optional(split);
        return *this;
    }

    DecoderFacadeBuilder &DecoderFacadeBuilder::withImageFlipping(unsigned int flippingMode)
    {
        options->imageFlipping = std::make_optional(flippingMode);
        return *this;
    }

    DecoderFacadeBuilder &DecoderFacadeBuilder::withPreProcessorResultVisitor(std::function<void(input::api::InputElement const &)> visitor)
    {
        options->preProcessorResultVisitor = std::make_optional(visitor);
        return *this;
    }

    DecoderFacadeBuilder &DecoderFacadeBuilder::withDetectorResultVisitor(std::function<void(detector::api::Result const &)> visitor)
    {
        options->detectorResultVisitor = std::make_optional(visitor);
        return *this;
    }

    DecoderFacadeBuilder &DecoderFacadeBuilder::withDecoderResultVisitor(std::function<void(decoder::api::Result const &)> visitor)
    {
        options->decoderResultVisitor = std::make_optional(visitor);
        return *this;
    }

    DecoderFacadeBuilder &DecoderFacadeBuilder::withInterpreterResultVisitor(std::function<void(std::string const &)> visitor)
    {
        options->interpreterResultVisitor = std::make_optional(visitor);
        return *this;
    }

    DecoderFacadeBuilder &DecoderFacadeBuilder::withAsynchronousLoad(bool loadAsynchronously)
    {
        options->asynchronousLoad = std::make_optional(loadAsynchronously);
        return *this;
    }

    DecoderFacadeBuilder &DecoderFacadeBuilder::withJsonIndent(int indent)
    {
        options->jsonIndent = std::make_optional(indent);
        return *this;
    }

    DecoderFacadeBuilder &DecoderFacadeBuilder::withClassifierFile(std::filesystem::path classifierFile)
    {
        options->classifierFile = std::make_optional(classifierFile);
        return *this;
    }

    DecoderFacade DecoderFacadeBuilder::build()
    {
        return DecoderFacade(context, options);
    }

    DecoderFacadeBuilder DecoderFacade::create(infrastructure::Context &c)
    {
        return DecoderFacadeBuilder(c);
    }

    class DecoderFacade::Internal
    {
        std::shared_ptr<DecoderFacadeBuilder::Options> options;

    public:
        infrastructure::Logger logger;
        infrastructure::DebugController &debugController;
        process::api::ExecutionPipe executionPipe;
        input::api::Loader const loader;
        dip::PreProcessor preProcessor;
        std::map<detector::api::DetectorType, std::shared_ptr<detector::api::Detector>> const detectors;
        std::shared_ptr<detector::api::Detector> detector;
        std::unique_ptr<decoder::api::Decoder> const decoder;
        std::unique_ptr<interpreter::api::SignatureVerifier> const signatureChecker;
        std::unique_ptr<interpreter::api::CertificateProvider> certificateProvider;
        std::unique_ptr<interpreter::api::Interpreter> const interpreter;

        Internal(infrastructure::Context &context, std::shared_ptr<DecoderFacadeBuilder::Options> o)
            : options(std::move(o)),
              logger(CREATE_LOGGER(context.getLoggerFactory())),
              debugController(context.getDebugController()),
              executionPipe(context),
              loader(context, options->getLoadOptions()),
              preProcessor(dip::PreProcessor::create(
                  context,
                  options->getPreProcessorOptions())),
              detectors(detector::api::Detector::createAll(
                  context,
                  options->getDetectorOptions())),
              decoder(decoder::api::Decoder::create(
                  context,
                  options->getDecoderOptions())),
              signatureChecker(options->uicPublicKeyXmlFile
                                   ? interpreter::api::SignatureVerifier::create(context, *options->uicPublicKeyXmlFile)
                                   : interpreter::api::SignatureVerifier::createDummy(context)),
              certificateProvider(options->vdvCertificateLdifFile
                                      ? interpreter::api::CertificateProvider::create(context, *options->vdvCertificateLdifFile)
                                      : interpreter::api::CertificateProvider::createDummy(context)),
              interpreter(interpreter::api::Interpreter::create(
                  context,
                  *signatureChecker,
                  *certificateProvider))
        {
            executionPipe
                .withPreparator(process::api::ExecutionPipe::DISABLED_PREPARATOR)
                .withDetector(process::api::ExecutionPipe::DISABLED_DETECTOR)
                .withDecoder([this](auto const &image)
                             {
                                auto result = decoder->decode(0, cv::Rect(0, 0, image.columns, image.lines), process::api::toOpenCv(image));
                                return result.isDecoded()
                                    ? std::make_optional(process::api::BarcodeBytes(std::move(result.payload)))
                                    : std::nullopt; })
                .withInterpreter([this](auto const &barcode)
                                 {
                    auto result = interpreter->interpret(barcode.getBytes(), "");
                    return result.has_value()
                        ? std::make_optional(process::api::Content(std::move(*result)))
                        : std::nullopt; });
        }

        DecoderFacadeBuilder::Options const &getOptions() const { return *options; }
    };

    static std::string toMinimalJson(std::string const &origin, std::vector<std::uint8_t> const &rawBytes, int indent)
    {
        return ::utility::JsonBuilder::object()
            .add("origin", origin)
            .add("raw", utility::base64::encode(rawBytes))
            .buildString(indent);
    }

    template <typename T>
    void DecoderFacade::decodeImage(
        input::api::InputElement inputElement,
        std::optional<dip::PreProcessorOptions> preProcessorOptions,
        std::function<void(T &&, std::string)> transformer)
    {
        auto source = internal->preProcessor.get(std::move(inputElement), preProcessorOptions);
        options.visitPreProcessorResult(source);
        if (!source.isValid())
        {
            LOG_INFO(internal->logger) << "Source could not be processed as input, ignoring: " << source.getAnnotation();
            return;
        }
        auto const detectionResult = internal->detector->detect(source.getImage());
        options.visitDetectorResult(detectionResult);
        detectionResult.for_each([&](auto const &contourDescriptor)
                                 {
                                        auto decoderResult = internal->decoder->decode(contourDescriptor);
                                        options.visitDecoderResult(decoderResult);
                                        if (!decoderResult.isDecoded())
                                        {
                                            if (options.getFailOnDecodingError())
                                            {
                                                throw std::runtime_error("Source could not be decoded: " + source.getAnnotation());
                                            }

                                            LOG_DEBUG(internal->logger) << "Source could not be decoded: " << source.getAnnotation();
                                            return;
                                        }
                                        transformer(std::move(decoderResult), source.getUniquePath().string()); });
    }

    template <typename T>
    void DecoderFacade::decodeImageFiles(
        std::filesystem::path path,
        std::optional<dip::PreProcessorOptions> preProcessorOptions,
        std::function<void(T &&, std::string)> transformer)
    {
        auto loadHandler = [&, this](auto &&inputElement)
        {
            decodeImage(std::move(inputElement), preProcessorOptions, transformer);
            return true;
        };

        if (options.getAsynchronousLoad())
        {
            internal->loader.loadAsync(path, loadHandler).get();
        }
        else
        {
            internal->loader.load(path, loadHandler);
        }
    }

    std::string DecoderFacade::interpretRawBytes(std::vector<std::uint8_t> bytes, std::string origin)
    {
        auto const json = internal->interpreter->interpret(bytes, origin, options.getJsonIndent());
        if (!json)
        {
            auto const message = "Interpretation failed, this could be due to version mismatch or missing implementation for the given type or just due to an error: " + origin;
            if (options.getFailOnInterpretationError())
            {
                throw std::runtime_error(message);
            }

            LOG_INFO(internal->logger) << message;

            auto result = toMinimalJson(origin, bytes, options.getJsonIndent());
            options.visitInterpreterResult(result);
            return result;
        }
        options.visitInterpreterResult(*json);
        return *json;
    }

    DecoderFacade::DecoderFacade(infrastructure::Context &c, std::shared_ptr<DecoderFacadeBuilder::Options> o)
        : internal(std::make_shared<Internal>(c, std::move(o))),
          options(internal->getOptions())
    {
        setDetectorType(options.getDetectorType());
        addParameterSupplier(internal->preProcessor);
        addParameterSupplier(internal->debugController);
    }

    dip::PreProcessor &DecoderFacade::getPreProcessor()
    {
        return internal->preProcessor;
    }

    input::api::LoadResult DecoderFacade::loadSupportedFiles(std::filesystem::path path)
    {
        if (options.getAsynchronousLoad())
        {
            return internal->loader.loadAsync(path);
        }
        else
        {
            return internal->loader.load(path);
        }
    }

    std::vector<detector::api::DetectorType> DecoderFacade::getSupportetDetectorTypes() const
    {
        // std::views not fully supported in clang15, so we use the default way. on upgrade to clang16/17..., switch over to views
        //
        // #if _LIBCPP_STD_VER >= 20
        // auto keys = std::views::keys(internal->detectors);
        // return {keys.begin(), keys.end()};
        // #else
        auto result = std::vector<detector::api::DetectorType>{};
        std::for_each(std::begin(internal->detectors), std::end(internal->detectors), [&](auto const &detector)
                      { result.push_back(detector.second->getType()); });
        return result;
        // #endif
    }

    std::string DecoderFacade::setDetectorType(detector::api::DetectorType type)
    {
        auto detector = internal->detectors.find(type);
        if (detector == internal->detectors.end())
        {
            throw std::runtime_error("Requested detector type not supported or initialized: " + std::to_string((unsigned int)type));
        }
        auto const previous = internal->detector;
        internal->detector = detector->second;
        if (previous)
        {
            replaceParameterSupplier(*previous, *internal->detector);
        }
        else
        {
            addParameterSupplier(*internal->detector);
        }
        return internal->detector->getName();
    }

    detector::api::DetectorType DecoderFacade::getDetectorType() const
    {
        return internal->detector->getType();
    }

    std::string DecoderFacade::decodeRawFileToJson(std::filesystem::path filePath)
    {
        auto const rawData = utility::readBinary(filePath);
        return decodeRawBytesToJson(rawData, filePath.string());
    }

    std::string DecoderFacade::decodeRawBytesToJson(std::vector<std::uint8_t> rawData, std::string origin)
    {
        return interpretRawBytes(std::move(rawData), origin);
    }

    std::string DecoderFacade::decodeRawBase64ToJson(std::string base64RawData, std::string origin)
    {
        return decodeRawBytesToJson(utility::base64::decode(base64RawData), origin);
    }

    std::vector<std::pair<std::string, std::string>> DecoderFacade::decodeImageFilesToJson(
        std::filesystem::path path,
        std::optional<dip::PreProcessorOptions> preProcessorOptions)
    {
        auto result = std::vector<std::pair<std::string, std::string>>{};
        decodeImageFiles<decoder::api::Result>(path, preProcessorOptions, [&](auto &&decoderResult, auto origin)
                                               { result.emplace_back(std::make_pair(std::move(origin), interpretRawBytes(std::move(decoderResult.payload), origin))); });
        return result;
    }

    std::vector<std::pair<std::string, std::vector<std::uint8_t>>> DecoderFacade::decodeImageFilesToRawBytes(
        std::filesystem::path path,
        std::optional<dip::PreProcessorOptions> preProcessorOptions)
    {
        auto result = std::vector<std::pair<std::string, std::vector<std::uint8_t>>>{};
        decodeImageFiles<decoder::api::Result>(path, preProcessorOptions, [&](auto &&decoderResult, auto origin)
                                               { result.emplace_back(std::make_pair(std::move(origin), std::move(decoderResult.payload))); });
        return result;
    }

    std::vector<std::pair<std::string, std::string>> DecoderFacade::decodeImageFilesToRawBase64(
        std::filesystem::path path,
        std::optional<dip::PreProcessorOptions> preProcessorOptions)
    {
        auto result = std::vector<std::pair<std::string, std::string>>{};
        decodeImageFiles<decoder::api::Result>(path, preProcessorOptions, [&](auto &&decoderResult, auto origin)
                                               { result.emplace_back(std::make_pair(origin, toMinimalJson(origin, decoderResult.payload, options.getJsonIndent()))); });
        return result;
    }

    std::vector<std::string> DecoderFacade::decodeImageToJson(input::api::InputElement inputElement)
    {
        auto result = std::vector<std::string>{};
        decodeImage<decoder::api::Result>(std::move(inputElement), std::nullopt, [&](auto &&decoderResult, auto origin)
                                          { result.emplace_back(interpretRawBytes(std::move(decoderResult.payload), origin)); });
        return result;
    }

    std::tuple<std::size_t, std::size_t, std::size_t> DecoderFacade::decodeToJson(std::filesystem::path path, std::function<void(process::api::Element)> handler)
    {
        auto loadFuture = internal->loader.load(path, internal->executionPipe);
        auto decoded = std::size_t(0);
        while (loadFuture.wait_for(std::chrono::milliseconds(50)) == std::future_status::timeout)
        {
            auto element = internal->executionPipe.dequeue(std::chrono::milliseconds(50));
            if (element)
            {
                if (element->hasContent())
                {
                    decoded++;
                    handler(std::move(*element));
                }
            }
        }
        while (!internal->executionPipe.empty())
        {
            auto element = internal->executionPipe.dequeue();
            if (element)
            {
                if (element->hasContent())
                {
                    decoded++;
                    handler(std::move(*element));
                }
            }
        }
        auto const [files, elements] = loadFuture.get();
        return std::make_tuple(files, elements, decoded);
    }

    DecoderFacade::ParameterTypeList DecoderFacade::supplyParameters() const
    {
        return getParameters();
    }
}
